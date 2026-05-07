#include "video_count.h"
#include <message.pb.h>

namespace ssy_videoplayer_data{

    const std::string VideoCountData::_cache_prefix = "video_count_";
    const std::string VideoCountData::_key_play_count = "playCount";
    const std::string VideoCountData::_key_like_count = "likeCount";

    VideoCountData::VideoCountData(odb::transaction& mtx, sw::redis::Transaction& rtx, CacheSync::ptr& cache_sync)
        : _mysql(mtx.database())
        , _redis_rtx(rtx)
        , _redis(rtx.redis())
        , _cache_sync(cache_sync) {}

    VideoCount::ptr VideoCountData::getCount(const std::string& vid) {
        auto count = getCountFromCache(vid);
        if (count) {
            return count;
        }
        count = getCountFromDB(vid);
        if (count) {
            insertCountToCache(vid, count);
        }
        return count;
    }
        
    // count时要增加/减少的数据，而不是要设置的数据
    void VideoCountData::updateVideoPlayCount(const std::string& vid, int count) {
        //更新缓存中的数据
        updatePlayCountToCache(vid, count);
    }
    void VideoCountData::updateVideoLikeCount(const std::string& vid, int count) {
        //更新缓存中的数据
        updateLikeCountToCache(vid, count);
    }

    VideoCount::ptr VideoCountData::getCountFromDB(const std::string& vid) {
        try {
            VideoCount::ptr count = std::make_shared<VideoCount>();
            //从数据库获取视频点赞量
            typedef odb::query<VideoPlayCount> PlayQuery;
            auto play_res(_mysql.query_one<VideoPlayCount>(PlayQuery::video_id == vid));
            if (play_res) {
                count->play_count = play_res->count;
            }
            //从数据库获取视频播放量
            typedef odb::query<VideoLikeCount> LikeQuery;
            auto like_res(_mysql.query_one<VideoLikeCount>(LikeQuery::video_id == vid));
            if (like_res) {
                count->like_count = like_res->count;
            }

            return count;
        } catch (const odb::exception& e) {
            ERR("从数据库获取视频统计数据失败: {}-{}", vid, e.what());
            throw vp_error::VPException(vp_error::VpError::DATABASE_OP_FAILED);
        }
    }
        
    void VideoCountData::removeCountFromCache(const std::string& vid) {
        try {
            std::string key = getCacheKey(vid);
            _redis.del(key);
        }catch (const sw::redis::Error& e) {
            ERR("从redis中删除视频统计数据缓存失败: {}-{}", vid, e.what());
            throw vp_error::VPException(vp_error::VpError::REDIS_OP_FAILED);
        }
    }
        
    void VideoCountData::insertCountToCache(const std::string& vid, VideoCount::ptr & count) {
        try {
            //1. 获取缓存key
            std::string key = getCacheKey(vid);

            //2. 根据video中的信息，组织unordered_map
            std::unordered_map<std::string, std::string> count_info;
            count_info[_key_play_count] = std::to_string(count->play_count);
            count_info[_key_like_count] = std::to_string(count->like_count);

            //3. 添加reids缓存
            _redis.hmset(key, count_info.begin(), count_info.end());
        } catch (const sw::redis::Error& e) {
            ERR("向redis中添加视频统计数据缓存失败: {}-{}", vid, e.what());
            throw vp_error::VPException(vp_error::VpError::REDIS_OP_FAILED);
        }
    }
        
    VideoCount::ptr VideoCountData::getCountFromCache(const std::string& vid) {
        try {
            //1. 获取缓存key
            std::string key = getCacheKey(vid);

            //2. 从缓存中获取视频信息
            std::unordered_map<std::string, std::string> count_info;
            _redis.hgetall(key, std::inserter(count_info, count_info.begin()));
            if (count_info.empty()) {
                return nullptr;
            }

            //3. 构造VideoCount::ptr对象，填充信息
            VideoCount::ptr count = std::make_shared<VideoCount>();
            count->play_count = std::stoi(count_info[_key_play_count]);
            count->like_count = std::stoi(count_info[_key_like_count]);
            
            return count;
        } catch (const sw::redis::Error& e) {
            ERR("从redis中获取视频统计数据缓存失败: {}-{}", vid, e.what());
            throw vp_error::VPException(vp_error::VpError::REDIS_OP_FAILED);
        }
    }
        
    std::string VideoCountData::getCacheKey(const std::string& vid) {
        return _cache_prefix + vid;
    }

    void VideoCountData::syncCache(const std::string& vid) {
        // 这里的缓存同步，不是双写删除同步
        // 而是发布延迟消息，在一定时间后，从缓存加载数据， 将播放量同步到数据库
        // 但是本质上，这里也只需要发布一条延迟消息即可
        api_message::CacheToDBMsg message;
        message.add_video_id(vid);
        _cache_sync->sync(message);
    }

    void VideoCountData::updatePlayCountToCache(const std::string& vid, int count) {
        while(true) {
            try {
                // 获取缓存key
                std::string key = getCacheKey(vid);
                // 进行缓存监控
                _redis.watch(key);
                // 判断缓存是否存在
                bool res = _redis.exists(key);
                if (res == false) {
                    // 如果缓存不存在： 从数据库加载数据，修改后，添加缓存
                    // 从数据库加载数据
                    auto video_count = getCountFromDB(vid);
                    if (video_count == nullptr) {
                        ERR("从数据库加载视频统计数据失败: {}", vid);
                        throw vp_error::VPException(vp_error::VpError::DATABASE_OP_FAILED);
                    }

                    // 修改数据
                    video_count->play_count += count;
                    
                    std::unordered_map<std::string, std::string> count_info;
                    count_info[_key_play_count] = std::to_string(video_count->play_count);
                    count_info[_key_like_count] = std::to_string(video_count->like_count);

                    //3. 添加reids缓存
                    _redis_rtx.hmset(key, count_info.begin(), count_info.end()).exec();
                    
                    auto ret = _redis.set(key + vid, "1", std::chrono::seconds(5), sw::redis::UpdateType::NOT_EXIST);
                    if (ret) {
                        syncCache(vid);  // 只发一次
                    }
                    return;
                }else {
                    // 如果缓存存在： 直接修改缓存
                    // 启动事务，进行缓存修改
                    _redis_rtx.hincrby(key, _key_play_count, count).exec();
                    return;
                }
            }catch(const sw::redis::WatchError &e) {
                //如果事务执行失败：原因可能会有很多，当前最可能的原因：key值被修改
                ERR("更新视频数据统计播放量缓存，事务期间，key值监控异常: {}-{}", vid, e.what());
            }catch (const std::exception& e) {
                ERR("向缓存更新视频统计数据播放量失败: {}-{}", vid, e.what());
                throw vp_error::VPException(vp_error::VpError::REDIS_OP_FAILED);
            }
        }
    }

    void VideoCountData::updateLikeCountToCache(const std::string &vid, int count) {
        while(true) {
            try {
                // 获取缓存key
                std::string key = getCacheKey(vid);
                // 进行缓存监控
                _redis.watch(key);
                // 判断缓存是否存在
                bool res = _redis.exists(key);
                if (res == false) {
                    // 如果缓存不存在： 从数据库加载数据，修改后，添加缓存
                    // 从数据库加载数据
                    auto video_count = getCountFromDB(vid);
                    if (video_count == nullptr) {
                        ERR("从数据库加载视频统计数据失败: {}", vid);
                        throw vp_error::VPException(vp_error::VpError::DATABASE_OP_FAILED);
                    }
                    // 修改数据
                    video_count->like_count += count;
                    
                    std::unordered_map<std::string, std::string> count_info;
                    count_info[_key_play_count] = std::to_string(video_count->play_count);
                    count_info[_key_like_count] = std::to_string(video_count->like_count);

                    //3. 添加reids缓存
                    _redis_rtx.hmset(key, count_info.begin(), count_info.end()).exec();
                    auto ret = _redis.set(key + vid, "1", std::chrono::seconds(5), sw::redis::UpdateType::NOT_EXIST);
                    if (ret) {
                        syncCache(vid);  // 只发一次
                    }
                    return;
                }else {
                    // 如果缓存存在： 直接修改缓存
                    // 启动事务，进行缓存修改
                    _redis_rtx.hincrby(key, _key_like_count, count).exec();
                    return;
                }
            }catch(const sw::redis::WatchError &e) {
                //如果事务执行失败：原因可能会有很多，当前最可能的原因：key值被修改
                ERR("更新视频数据统计点赞量缓存，事务期间，key值监控异常: {}-{}", vid, e.what());
            }catch (const std::exception& e) {
                ERR("向缓存更新视频统计数据点赞量失败: {}-{}", vid, e.what());
                throw vp_error::VPException(vp_error::VpError::REDIS_OP_FAILED);
            }
        }
    }

    void VideoCountData::syncCacheToDB(const std::string& vid, 
                                        const std::shared_ptr<odb::database>& mysql,
                                        const std::shared_ptr<sw::redis::Redis>& redis,
                                        const CacheSync::ptr& delete_sync) {
        auto rtx = redis->transaction(false, false);
        auto redis_temp = rtx.redis();
        while(true) {
            try {
                std::string key = getCacheKey(vid);
                // 1. 缓存统计数据监控
                redis_temp.watch(key); //监控处理期间缓存中的统计数据不能被改变
                // 2. 获取缓存中的统计数据
                std::unordered_map<std::string, std::string> count_info;
                redis_temp.hgetall(key, std::inserter(count_info, count_info.begin()));
                if (count_info.empty()) {
                    return;
                }

                //3. 构造VideoCount::ptr对象，填充信息
                VideoCount::ptr count = std::make_shared<VideoCount>();
                count->play_count = std::stoi(count_info[_key_play_count]);
                count->like_count = std::stoi(count_info[_key_like_count]);

                // 3. 从数据库获取视频元信息并进行更新播放量字段
                odb::transaction mtx(mysql->begin());
                auto& mysql_temp = mtx.database();
                typedef odb::query<Video> Query;
                Video::ptr video(mysql_temp.query_one<Video>(Query::video_id == vid));

                // 4. 修改更新视频元信息中的播放量字段（只同步播放量字段）
                if (!video) {
                    WRN("在同步视频统计数据时，未找到视频元信息: {}", vid);
                    return;
                }
                DBG("向数据库同步播放量: {} - {}", vid, count->play_count);
                video->set_play_count(count->play_count);
                mysql_temp.update(*video);
                mtx.commit();

                // 5. 删除缓存中的统计数据
                rtx.del(key).exec(); //这里必须使用事务删除缓存中的统计数据 --事务执行期间如果缓存发生了改变就会抛异常重新处理

                // 6. 发布延迟的同步删除消息（对缓存中的统计数据进行二次延迟删除）
                api_message::DeleteCacheMsg del_msg;
                del_msg.add_key(key);
                delete_sync->sync(del_msg);

            }catch(const sw::redis::WatchError &e) {
                //如果事务执行失败：原因可能会有很多，当前最可能的原因：key值被修改
                ERR("同步播放量统计数据到数据库, 事务期间, key值监控异常: {}-{}", vid, e.what());
            }catch (const std::exception& e) {
                ERR("同步播放量统计数据到数据库失败: {}-{}", vid, e.what());
                return;
            }
        }
    }
}