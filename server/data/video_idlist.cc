#include "video_idlist.h"
#include <message.pb.h>

namespace ssy_videoplayer_data{
    
    const size_t VideoIdListData::_list_cache_size = 1000;
    const size_t VideoIdListData::_expire_time = 600;
    const std::string VideoIdListData::_key_main_page_list = "main_page_list";
    const std::string VideoIdListData::_key_user_page_list_prefix = "user_page_list_";
    const std::string VideoIdListData::_key_catgory_page_list_prefix = "catgory_page_list_";
    const std::string VideoIdListData::_key_tag_page_list_prefix = "tag_page_list_";

    VideoIdListData::VideoIdListData(odb::transaction& mtx, sw::redis::Transaction& rtx, const vp_sync::CacheSync::ptr& sync)
        : _mysql(mtx.database())
        , _redis(rtx.redis())
        , _cache_sync(sync) {}

    std::vector<std::string> VideoIdListData::getMainPageList(size_t page, size_t count) {
        std::vector<std::string> result;
        // 1. 从缓存获取视频ID列表：    
        result = getMainPageListFromCache(page, count);
        
        if (result.size() == count) { 
            return result;                      // 获取到了足量数据；  则直接返回数据
        }    
        
        // 缓存未命中  获取的数据不足量  => 从数据库获取数据
        // 2. 从数据库获取视频ID列表： 如果时未命中则添加缓存
        if (result.size() == 0 && count <= _list_cache_size) {
            auto list = getMainPageListFromDB();
            insertMainPageListToCache(list);   //缓存未命中，则获取1000条数据添加缓存

            //组织要返回的ID，需要注意的时list中可能有1000条数据，人家获取的只是其中的区间ID即可
            for (int i = page * count; i < (page+1) * count && i < list.size(); i++) {
                result.push_back(list[i].video_id);
            }
        }else {
            //不需要添加缓存，直接组织数据进行返回即可
            auto list = getMainPageListFromDB(page, count); //获取指定区间数据
            //组织要返回的ID
            result.clear();
            for (int i = 0; i < count && i < list.size(); i++) {
                result.push_back(list[i].video_id);
            }
        }

        return result;
    }

    //缓存数据量小于1000，或者视频ID在列表中
    void VideoIdListData::syncMainPageCache(const std::string& video_id) {
        // 1. 获取缓存key
        std::string key = getMainPageKey();
        // 2. 判断视频ID，是否则当前的列表缓存中； 若在则需要同步删除缓存后返回
        auto score = _redis.zscore(key, video_id);
        if (score)  {
            return syncCache(key);
        }
        // 3. 从缓存获取数据量，判断是否小于1000； 若小于1000则需要同步删除缓存后返回
        auto size = _redis.zcard(key);
        if (size < _list_cache_size) {
            return syncCache(key);
        }
    }

    std::string VideoIdListData::getMainPageKey() {
        return _key_main_page_list;
    }
    std::string VideoIdListData::getUserPageKey(const std::string& uid) {
        return _key_user_page_list_prefix + uid;
    }
    std::string VideoIdListData::getCatgoryPageKey(unsigned int catgory_type) {
        return _key_catgory_page_list_prefix + std::to_string(catgory_type);
    }
    std::string VideoIdListData::getTagPageKey(unsigned int tag_type) {
        return _key_tag_page_list_prefix + std::to_string(tag_type);
    }

    //删除缓存，并发布延迟删除消息
    void VideoIdListData::syncCache(const std::string& key) {
        try {
            _redis.del(key);
            _cache_sync->sync(key);
        }catch (const sw::redis::Error &e) {
            ERR("同步缓存数据失败: {}-{}", key, e.what());
            throw vp_error::VPException(vp_error::VpError::REDIS_OP_FAILED);
        }
    }
    
    std::vector<VideoMainIdList> VideoIdListData::getMainPageListFromDB() {
        std::vector<VideoMainIdList> return_val;
        try {
            typedef odb::query<VideoMainIdList> Query;
            typedef odb::result<VideoMainIdList> Result;
            Query cond(Query::status == VideoStatus::ONLINE);
            auto limit = DESC_LIMIT_PAGE(0, _list_cache_size); //从偏移0开始获取1000条数据
            Result result(_mysql.query<VideoMainIdList>(cond + limit));
            for (auto &r : result) {
                return_val.push_back(r);
            }
        }catch (const odb::exception &e) {
            ERR("从数据库获取全量主页视频ID列表失败: {}", e.what());
            throw vp_error::VPException(vp_error::VpError::DATABASE_OP_FAILED);
        }
        return return_val;
    }

    void VideoIdListData::insertMainPageListToCache(const std::vector<VideoMainIdList>& list) {
        // 1. 获取缓存key
        std::string key = getMainPageKey();
        try {
            // 2. 组织数据
            std::unordered_map<std::string, double> video_info;
            for (auto& r : list) {
                video_info[r.video_id] = (size_t)boost::posix_time::to_time_t(r.order_field);
            }
            
            if(video_info.empty() == false) {
                // 3. 添加缓存
                _redis.zadd(key, video_info.begin(), video_info.end());
                // 4. 设置过期时间
                _redis.expire(key, _expire_time + ssy_util::Random::number(0, _expire_time));
            }
        }catch (const sw::redis::Error &e) {
            ERR("向缓存添加主页视频列表失败: {}-{}", key, e.what());
            throw vp_error::VPException(vp_error::VpError::REDIS_OP_FAILED);
        }
    }
    
    std::vector<VideoMainIdList> VideoIdListData::getMainPageListFromDB(size_t page, size_t count) {
        //获取指定区间数据
        std::vector<VideoMainIdList> return_val;
        try {
            typedef odb::query<VideoMainIdList> Query;
            typedef odb::result<VideoMainIdList> Result;
            Query cond(Query::status == VideoStatus::ONLINE);
            auto limit = DESC_LIMIT_PAGE(page, count); //获取区间数据
            Result result(_mysql.query<VideoMainIdList>(cond + limit));
            for (auto &r : result) {
                return_val.push_back(r);
            }
        }catch (const odb::exception &e) {
            ERR("从数据库获取区间主页视频ID列表失败: {}", e.what());
            throw vp_error::VPException(vp_error::VpError::DATABASE_OP_FAILED);
        }
        return return_val;
    }
    
    std::vector<std::string> VideoIdListData::getMainPageListFromCache(size_t page, size_t count) {
        std::vector<std::string> return_val;
        //1. 获取缓存key
        std::string key = getMainPageKey();
        try {
            //2. 从缓存获取数据:以降序获取
            _redis.zrevrange(key, page * count, (page+1) * count - 1, std::back_inserter(return_val));
        }catch (const sw::redis::Error &e) {
            ERR("从缓存获取主页视频列表失败: {}-{}", key, e.what());
            throw vp_error::VPException(vp_error::VpError::REDIS_OP_FAILED);
        }
        return return_val;
    }
    
    std::vector<std::string> VideoIdListData::getUserPageList(const std::string& uid, size_t page, size_t count) {
        std::vector<std::string> result;
        // 1. 从缓存获取视频ID列表：    
        result = getUserPageListFromCache(uid, page, count);
        // 获取到了足量数据；  则直接返回数据
        if (result.size() != 0) {
            return result;
        }
        
        // 2. 从数据库获取视频ID列表： 如果时未命中则添加缓存
        auto list = getUserPageListFromDB(uid); 
        insertUserPageListToCache(uid, list);
        for (int i = page * count; i < (page+1) * count && i < list.size(); i++) {
            result.push_back(list[i].video_id);
        }

        return result;
    }

    std::vector<std::string> VideoIdListData::getCatgoryPageList(unsigned int catgory_type, size_t page, size_t count) {
        std::vector<std::string> result;
        // 1. 从缓存获取视频ID列表：    
        result = getCatgoryPageListFromCache(catgory_type, page, count);
        //  1-获取到了足量数据；  则直接返回数据
        if (result.size() == count) {
            return result;
        }
        //  缓存未命中 获取的数据不足量 => 从数据库获取数据
        // 2. 从数据库获取视频ID列表： 如果时未命中则添加缓存
        if (result.size() == 0 && count <= _list_cache_size) {
            auto list = getCatgoryPageListFromDB(catgory_type); 
            insertCatgoryPageListToCache(catgory_type, list);
            
            //组织要返回的ID，需要注意的时list中可能有1000条数据，人家获取的只是其中的区间ID即可
            for (int i = page * count; i < (page+1) * count && i < list.size(); i++) {
                result.push_back(list[i].video_id);
            }
        }else {
            //不需要添加缓存，直接组织数据进行返回即可
            auto list = getCatgoryPageListFromDB(catgory_type, page, count); //获取指定区间数据
            //组织要返回的ID
            result.clear();
            for (int i = 0; i < count && i < list.size(); i++) {
                result.push_back(list[i].video_id);
            }
        }

        return result;
    }

    std::vector<std::string> VideoIdListData::getTagPageList(unsigned int tag_type, size_t page, size_t count) {
        std::vector<std::string> result;
        // 1. 从缓存获取视频ID列表：    
        result = getTagPageListFromCache(tag_type, page, count);
        //  1-获取到了足量数据；  则直接返回数据
        if (result.size() == count) {
            return result;
        }

        //  缓存未命中 获取的数据不足量 => 从数据库获取数据
        // 2. 从数据库获取视频ID列表： 如果时未命中则添加缓存
        if (result.size() == 0 && count <= _list_cache_size) {
            auto list = getTagPageListFromDB(tag_type); 
            //缓存未命中，则获取1000条数据添加缓存
            insertTagPageListToCache(tag_type, list);
            //组织要返回的ID，需要注意的时list中可能有1000条数据，人家获取的只是其中的区间ID即可
            for (int i = page * count; i < (page+1) * count && i < list.size(); i++) {
                result.push_back(list[i].video_id);
            }
        }else {
            //不需要添加缓存，直接组织数据进行返回即可
            auto list = getTagPageListFromDB(tag_type, page, count); //获取指定区间数据
            //组织要返回的ID
            result.clear();
            for (int i = 0; i < count && i < list.size(); i++) {
                result.push_back(list[i].video_id);
            }
        }

        return result;
    }
    
    StatusVideoList::ptr VideoIdListData::getStatusPageList(VideoStatus status, size_t page, size_t count) {
        return getStatusPageListFromDB(status, page, count);
    }

    void VideoIdListData::syncPageListCache(const std::string& vid, const std::string& uid, unsigned int catgory_type, std::vector<unsigned int> tag_type){
        syncMainPageCache(vid);
        syncUserPageCache(uid, vid);
        syncCatgoryPageCache(catgory_type, vid);
        for (auto& t : tag_type) {
            syncTagPageCache(t, vid);
        }
    }

    void VideoIdListData::syncUserPageCache(const std::string &uid, const std::string& video_id) {
        // 1. 获取缓存key
        std::string key = getUserPageKey(uid);
        return syncCache(key);
    }

    void VideoIdListData::syncCatgoryPageCache(unsigned int catgory_type, const std::string& video_id) {
        // 1. 获取缓存key
        std::string key = getCatgoryPageKey(catgory_type);
        // 2. 判断视频ID，是否则当前的列表缓存中； 若在则需要同步删除缓存后返回
        auto score = _redis.zscore(key, video_id);
        if (score)  {
            return syncCache(key);
        }
        // 3. 从缓存获取数据量，判断是否小于1000； 若小于1000则需要同步删除缓存后返回
        auto size = _redis.zcard(key);
        if (size < _list_cache_size) {
            return syncCache(key);
        }
    }

    void VideoIdListData::syncTagPageCache(unsigned int tag_type, const std::string& video_id) {
        // 1. 获取缓存key
        std::string key = getTagPageKey(tag_type);
        // 2. 判断视频ID，是否则当前的列表缓存中； 若在则需要同步删除缓存后返回
        auto score = _redis.zscore(key, video_id);
        if (score)  {
            return syncCache(key);
        }
        // 3. 从缓存获取数据量，判断是否小于1000； 若小于1000则需要同步删除缓存后返回
        auto size = _redis.zcard(key);
        if (size < _list_cache_size) {
            return syncCache(key);
        }
    }

    std::vector<VideoUserPlayIdList> VideoIdListData::getUserPageListFromDB(const std::string& uid) {
        std::vector<VideoUserPlayIdList> return_val;
        try {
            typedef odb::query<VideoUserPlayIdList> Query;
            typedef odb::result<VideoUserPlayIdList> Result;
            Query cond(Query::status == VideoStatus::ONLINE && Query::uploader_uid == uid);
            auto limit = DESC_LIMIT_PAGE(0, _list_cache_size); 
            Result result(_mysql.query<VideoUserPlayIdList>(cond + limit));
            for (auto &r : result) {
                return_val.push_back(r);
            }
        }catch (const odb::exception &e) {
            ERR("从数据库获取全量用户视频ID列表失败: {}", e.what());
            throw vp_error::VPException(vp_error::VpError::DATABASE_OP_FAILED);
        }
        return return_val;
    }

    std::vector<VideoCatgoryPlayIdList> VideoIdListData::getCatgoryPageListFromDB(unsigned int catgory_type) {
        //获取默认1000条数据
        return getCatgoryPageListFromDB(catgory_type, 0, _list_cache_size);
    }
    std::vector<VideoCatgoryPlayIdList> VideoIdListData::getCatgoryPageListFromDB(unsigned int catgory_type, size_t page, size_t count) {
        std::vector<VideoCatgoryPlayIdList> return_val;
        try {
            // _mysql.tracer(odb::stderr_full_tracer);
            typedef odb::query<VideoCatgoryPlayIdList> Query;
            typedef odb::result<VideoCatgoryPlayIdList> Result;

            Query cond(Query::Video::status == VideoStatus::ONLINE && Query::VideoCatgoryTag::catgory_id == catgory_type);
            auto limit = DESC_LIMIT_PAGE(page, count); 
            Result result(_mysql.query<VideoCatgoryPlayIdList>(cond + limit));
            for (auto &r : result) {
                return_val.push_back(r);
            }
        }catch (const odb::exception &e) {
            ERR("从数据库获取分类视频ID列表失败: {}", e.what());
            throw vp_error::VPException(vp_error::VpError::DATABASE_OP_FAILED);
        }
        return return_val;
    }
    
    std::vector<VideoTagPlayIdList> VideoIdListData::getTagPageListFromDB(unsigned int tag_type) {
        return getTagPageListFromDB(tag_type, 0, _list_cache_size);
    }
    std::vector<VideoTagPlayIdList> VideoIdListData::getTagPageListFromDB(unsigned int tag_type, size_t page, size_t count) {
        std::vector<VideoTagPlayIdList> return_val;
        try {
            typedef odb::query<VideoTagPlayIdList> Query;
            typedef odb::result<VideoTagPlayIdList> Result;
            Query cond(Query::Video::status == VideoStatus::ONLINE && Query::VideoCatgoryTag::tag_id == tag_type);
            auto limit = DESC_LIMIT_PAGE(page, count);
            Result result(_mysql.query<VideoTagPlayIdList>(cond + limit));
            for (auto &r : result) {
                return_val.push_back(r);
            }
        }catch (const odb::exception &e) {
            ERR("从数据库获取标签视频ID列表失败: {}", e.what());
            throw vp_error::VPException(vp_error::VpError::DATABASE_OP_FAILED);
        }
        return return_val;
    }

    StatusVideoList::ptr VideoIdListData::getStatusPageListFromDB(VideoStatus status, size_t page, size_t count) {
        StatusVideoList::ptr return_val;
        try {
            //获取视频信息列表
            typedef odb::query<VideoStatusIdList> Query;
            typedef odb::result<VideoStatusIdList> Result;
            Query cond;
            if (status != VideoStatus::UNKNOWN) {
                cond = Query(Query::status == status);
            }
            auto limit = ASC_LIMIT_PAGE(page, count); 
            Result result(_mysql.query<VideoStatusIdList>(cond + limit));

            //获取指定状态视频总量
            typedef odb::query<VideoStatusIdList> CountQuery;
            VideoStatusCount::ptr count_result(_mysql.query_one<VideoStatusCount>(cond));

            return_val = std::make_shared<StatusVideoList>();
            if (count_result) return_val->total = count_result->count;
            for (auto &r : result) {
                return_val->videos.push_back(r.video);
            }
        }catch (const odb::exception &e) {
            ERR("从数据库获取标签视频ID列表失败: {}", e.what());
            throw vp_error::VPException(vp_error::VpError::DATABASE_OP_FAILED);
        }
        return return_val;
    }

    void VideoIdListData::insertUserPageListToCache(const std::string& uid, const std::vector<VideoUserPlayIdList>& list) {
        // 1. 获取缓存key
        std::string key = getUserPageKey(uid);
        try {
            // 2. 组织数据
            std::unordered_map<std::string, double> video_info;
            for (auto &r : list) {
                video_info[r.video_id] = r.order_field;
            }
            if(video_info.empty() == false) {
                // 3. 添加缓存
                _redis.zadd(key, video_info.begin(), video_info.end());
                // 4. 设置过期时间
                _redis.expire(key, _expire_time + ssy_util::Random::number(0, _expire_time));
            }
        }catch (const sw::redis::Error &e) {
            ERR("向缓存添加用户视频列表失败: {}-{}", key, e.what());
            throw vp_error::VPException(vp_error::VpError::REDIS_OP_FAILED);
        }
    }
    
    void VideoIdListData::insertCatgoryPageListToCache(unsigned int catgory_type, const std::vector<VideoCatgoryPlayIdList>& list) {
        // 1. 获取缓存key
        std::string key = getCatgoryPageKey(catgory_type);
        try {
            // 2. 组织数据
            std::unordered_map<std::string, double> video_info;
            for (auto &r : list) {
                video_info[r.video_id] = r.order_field;
            }
            if(video_info.empty() == false) {
                // 3. 添加缓存
                _redis.zadd(key, video_info.begin(), video_info.end());
                // 4. 设置过期时间
                _redis.expire(key, _expire_time + ssy_util::Random::number(0, _expire_time));
            }
        }catch (const sw::redis::Error &e) {
            ERR("向缓存添加分类视频列表失败: {}-{}", key, e.what());
            throw vp_error::VPException(vp_error::VpError::REDIS_OP_FAILED);
        }
    }

    void VideoIdListData::insertTagPageListToCache(unsigned int tag_type, const std::vector<VideoTagPlayIdList>& list) {
        // 1. 获取缓存key
        std::string key = getTagPageKey(tag_type);
        try {
            // 2. 组织数据
            std::unordered_map<std::string, double> video_info;
            for (auto &r : list) {
                video_info[r.video_id] = r.order_field;
            }
            if(video_info.empty() == false) {
                // 3. 添加缓存
                _redis.zadd(key, video_info.begin(), video_info.end());
                // 4. 设置过期时间
                _redis.expire(key, _expire_time + ssy_util::Random::number(0, _expire_time));
            }
        }catch (const sw::redis::Error &e) {
            ERR("向缓存添加标签视频列表失败: {}-{}", key, e.what());
            throw vp_error::VPException(vp_error::VpError::REDIS_OP_FAILED);
        }
    }

    std::vector<std::string> VideoIdListData::getUserPageListFromCache(const std::string& uid, size_t page, size_t count) {
        std::vector<std::string> return_val;
        //1. 获取缓存key
        std::string key = getUserPageKey(uid);
        try {
            //2. 从缓存获取数据:以降序获取
            _redis.zrevrange(key, page * count, (page+1) * count - 1, std::back_inserter(return_val));
        }catch (const sw::redis::Error &e) {
            ERR("从缓存获取用户视频列表失败: {}-{}", key, e.what());
            throw vp_error::VPException(vp_error::VpError::REDIS_OP_FAILED);
        }
        return return_val;
    }
    std::vector<std::string> VideoIdListData::getCatgoryPageListFromCache(unsigned int catgory_type, size_t page, size_t count) {
        std::vector<std::string> return_val;
        //1. 获取缓存key
        std::string key = getCatgoryPageKey(catgory_type);
        try {
            //2. 从缓存获取数据:以降序获取
            _redis.zrevrange(key, page * count, (page+1) * count - 1, std::back_inserter(return_val));
        }catch (const sw::redis::Error &e) {
            ERR("从缓存获取分类视频列表失败: {}-{}", key, e.what());
            throw vp_error::VPException(vp_error::VpError::REDIS_OP_FAILED);
        }
        return return_val;
    }
    
    std::vector<std::string> VideoIdListData::getTagPageListFromCache(unsigned int tag_type, size_t page, size_t count) {
        std::vector<std::string> return_val;
        //1. 获取缓存key
        std::string key = getTagPageKey(tag_type);
        try {
            //2. 从缓存获取数据:以降序获取
            _redis.zrevrange(key, page * count, (page+1) * count - 1, std::back_inserter(return_val));
        }catch (const sw::redis::Error &e) {
            ERR("从缓存获取标签视频列表失败: {}-{}", key, e.what());
            throw vp_error::VPException(vp_error::VpError::REDIS_OP_FAILED);
        }
        return return_val;
    }
}