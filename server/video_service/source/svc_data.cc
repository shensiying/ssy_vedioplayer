#include "svc_data.h"

namespace svc_video {

    SvcData::SvcData(const std::shared_ptr<sw::redis::Redis> &redis, 
                    const std::shared_ptr<odb::database> &mysql,
                    const ssy_elastic::ESClient::ptr &es_client,
                    const ssy_videoplayer_data::CacheSync::ptr &cache_to_db_sync,
                    const ssy_videoplayer_data::CacheSync::ptr &cache_delete_sync,
                    const ssy_videoplayer_data::RemoveCache::ptr &del_sync,
                    const ssy_mq::Publisher::ptr &del_file_publisher,
                    const ssy_mq::Publisher::ptr &transcode_publisher)
        : _redis(redis)
        , _mysql(mysql)
        , _es_client(es_client)
        , _cache_to_db_sync(cache_to_db_sync)
        , _cache_delete_sync(cache_delete_sync)
        , _del_sync(del_sync)
        , _del_file_publisher(del_file_publisher)
        , _transcode_publisher(transcode_publisher) {}
        
    std::string SvcData::getSessionUser(const std::string& ssid, odb::transaction& mtx, sw::redis::Transaction& rtx) {
        ssy_videoplayer_data::SessionData sd(mtx, rtx, _del_sync);
        auto ss = sd.selectBySid(ssid);
        if (!ss) {
            ERR("会话信息不存在: {}", ssid);
            throw vp_error::VPException(vp_error::VpError::SESSION_INVALID);
        }
        auto cur_uid = ss->user_id();
        if (!cur_uid) {
            ERR("会话用户不存在: {}", ssid);
            throw vp_error::VPException(vp_error::VpError::SESSION_NOT_LOGIN);
        }
        return *cur_uid;
    }

    void SvcData::newVideo(const std::string& ssid, const api_message::NewVideoInfo& info) {
        try {
            odb::transaction mtx(_mysql->begin());
            auto rtx = _redis->transaction(false, false);

            // 1. 通过会话ID，获取会话信息，提取当前上传用户ID（若会话不存在则直接抛异常返回）
            std::string cur_uid = getSessionUser(ssid, mtx, rtx);

            // 2. 构造视频元信息对象，初始化状态为转码中状态 
            std::string video_id = ssy_util::Random::code(_uuid_length);
            ssy_videoplayer_data::Video  video;
            video.set_video_id(video_id);
            video.set_title(info.videotitle());
            video.set_summary(info.videodesc());
            video.set_cover_fid(info.photofileid());
            video.set_video_fid(info.videofileid());
            video.set_uploader_uid(cur_uid);
            video.set_duration(info.duration());

            // 3. 向数据库中新增视频元信息
            ssy_videoplayer_data::VideoData vd(mtx, rtx, _cache_delete_sync);
            vd.insert(video);

            // 4. 向数据库中新增视频分类标签信息
            ssy_videoplayer_data::VideoCatgoryTagData vctd(mtx);
            for (int i = 0; i < info.videotag_size(); i++) {
                vctd.insert(video_id, info.videotype(), info.videotag(i));
            }

            // 5. 发布视频转码消息
            api_message::HLSTranscodeMsg msg;
            msg.add_video_id(video_id);
            _transcode_publisher->publish(msg.SerializeAsString());
            
            // 6. 提交事务
            mtx.commit();
        }catch (const vp_error::VPException& e) {
            ERR("新增视频元信息失败: {}", e.what());
            throw;
        }catch (const std::exception& e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
    }

    void SvcData::delVideo(const std::string& ssid, const std::string& vid) {
        try {
            odb::transaction mtx(_mysql->begin());
            auto rtx = _redis->transaction(false, false);

            // 1. 通过会话ID，获取会话信息，提取当前上传用户ID（若会话不存在则直接抛异常返回）
            std::string cur_uid = getSessionUser(ssid, mtx, rtx);
            
            // 2. 通过视频ID，删除并获取视频信息 （判断上传用户是否一致）
            ssy_videoplayer_data::VideoData vd(mtx, rtx, _cache_delete_sync);
            auto video = vd.get(vid);
            if (!video) {
                ERR("视频信息不存在: {}", vid);
                throw vp_error::VPException(vp_error::VpError::VIDEO_NOT_EXISTS);
            }
            if (video->uploader_uid() != cur_uid) {
                ERR("视频上传用户不一致: {}, {}", video->uploader_uid(), cur_uid);
                throw vp_error::VPException(vp_error::VpError::PERMISSION_DENIED);
            }
            
            // 3 获取视频分类标签信息，同步视频列表缓存
            ssy_videoplayer_data::VideoCatgoryTagData vctd(mtx);
            unsigned int catgory_id;
            std::vector<unsigned int> tag_ids;
            vctd.getCatgoryTags(vid, catgory_id, tag_ids);

            // 4. 删除视频信息
            vd.remove(vid);
            // 5. 删除视频分类标签信息
            vctd.remove(vid);
            // 6. 删除视频点赞信息
            ssy_videoplayer_data::VideoLikeData vld(mtx);
            vld.remove(vid);
            // 7. 删除视频弹幕信息
            ssy_videoplayer_data::BarrageData bd(mtx);
            bd.remove(vid);
            // 8. 删除搜索引擎中视频信息
            ssy_videoplayer_data::VideoSearchData vsd(_es_client);
            vsd.remove(vid);

            // 9. 发布删除视频文件，以及封面图片文件消息
            api_message::DeleteFileMsg msg;
            msg.add_file_id(video->video_fid());
            msg.add_file_id(video->cover_fid());
            _del_file_publisher->publish(msg.SerializeAsString());

            ssy_videoplayer_data::VideoIdListData vild(mtx, rtx, _cache_delete_sync);
            vild.syncPageListCache(video->video_id(), video->uploader_uid(), catgory_id, tag_ids);
            // 10. 提交事务
            mtx.commit();
        }catch (const vp_error::VPException &e) {
            ERR("删除视频失败: {}", e.what());
            throw;
        }catch (const std::exception &e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
    }

    bool SvcData::judgeLike(const std::string& ssid, const std::string& vid) {
        try {
            // 1. 初始化事务对象
            odb::transaction mtx(_mysql->begin());
            auto rtx = _redis->transaction(false, false);
            // 2. 通过会话ID，获取会话信息，提取当前上传用户ID（若会话不存在则直接抛异常返回）
            std::string cur_uid = getSessionUser(ssid, mtx, rtx);
            // 3. 判断该用户是否对指定视频进行了点赞
            ssy_videoplayer_data::VideoLikeData vld(mtx);
            bool result = vld.judge(vid, cur_uid);
            // 4. 提交事务
            mtx.commit();
            return result;
        }catch (const vp_error::VPException &e) {
            ERR("点赞判断失败: {}", e.what());
            throw;
        }catch (const std::exception &e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
    }

    void SvcData::likeVideo(const std::string& ssid, const std::string& vid) {
        try {
            // 1. 初始化事务对象
            odb::transaction mtx(_mysql->begin());
            auto rtx = _redis->transaction(false, false);

            // 2. 通过会话ID，获取会话信息，提取当前上传用户ID（若会话不存在则直接抛异常返回）
            std::string cur_uid = getSessionUser(ssid, mtx, rtx);
            
            // 3. 判断该用户是否对指定视频进行了点赞
            ssy_videoplayer_data::VideoLikeData vld(mtx);
            bool result = vld.judge(vid, cur_uid);
            if (!result) {
                // 4. 若没有点赞，则新增点赞信息
                vld.insert(vid, cur_uid);
            }else {
                // 5. 若已经点赞，则删除点赞信息
                vld.cancel(vid, cur_uid);
            }
            
            // 6. 更新缓存中的视频点赞量，以及用户视频点赞量
            ssy_videoplayer_data::VideoCountData vcd(mtx, rtx, _cache_to_db_sync);
            vcd.updateVideoLikeCount(vid, result ? -1 : 1);
            ssy_videoplayer_data::UserCountData ucd(mtx, _redis);
            ucd.updateLikeCount(cur_uid, result? -1 : 1);

            // 7. 提交事务
            mtx.commit();
        }catch (const vp_error::VPException &e) {
            ERR("视频点赞操作失败: {}", e.what());
            throw;
        }catch (const std::exception &e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
    }
        
    void SvcData::playVideo(const std::string& ssid, const std::string& vid) {
        try {
            // 1. 初始化事务对象
            odb::transaction mtx(_mysql->begin());
            auto rtx = _redis->transaction(false, false);
            
            // 2. 通过视频ID获取视频信息，提取视频上传用户ID
            ssy_videoplayer_data::VideoData vd(mtx, rtx, _cache_delete_sync);
            auto video = vd.get(vid);
            if (!video) {
                ERR("视频信息不存在: {}", vid);
                throw vp_error::VPException(vp_error::VpError::VIDEO_NOT_EXISTS);
            }

            // 3. 更新视频播放量
            ssy_videoplayer_data::VideoCountData vcd(mtx, rtx, _cache_to_db_sync);
            vcd.updateVideoPlayCount(vid, 1);

            // 4. 更新用户视频播放量
            ssy_videoplayer_data::UserCountData ucd(mtx, _redis);
            ucd.updatePlayCount(video->uploader_uid(), 1);

            // 5. 提交事务
            mtx.commit();
        }catch (const vp_error::VPException &e) {
            ERR("视频播放量更新失败: {}", e.what());
            throw;
        }catch (const std::exception &e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
    }
        
    void SvcData::newBarrage(const std::string& ssid, const api_message::BarrageInfo& info) {
        try {
            // 1. 初始化事务对象
            odb::transaction mtx(_mysql->begin());
            auto rtx = _redis->transaction(false, false);

            // 2. 通过会话ID，获取会话信息，提取当前上传用户ID（若会话不存在则直接抛异常返回）
            std::string cur_uid = getSessionUser(ssid, mtx, rtx);

            // 3. 生成弹幕ID，构造弹幕信息对象
            std::string barrage_id = ssy_util::Random::code(_uuid_length);
            ssy_videoplayer_data::Barrage barrage;
            barrage.set_barrage_id(barrage_id);
            barrage.set_video_id(info.videoid());
            barrage.set_user_id(cur_uid);
            barrage.set_content(info.barragecontent());
            barrage.set_time(info.barragetime());
            
            // 4. 向数据库中新增弹幕信息
            ssy_videoplayer_data::BarrageData bd(mtx);
            bd.insert(barrage);

            // 5. 提交事务
            mtx.commit();
        }catch (const vp_error::VPException &e) {
            ERR("新增弹幕信息失败: {}", e.what());
            throw;
        }catch (const std::exception &e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
    }
        
    std::vector<api_message::BarrageInfo> SvcData::getBarrage(const std::string& ssid, const std::string& vid) {
        try {
            //1. 初始化事务对象
            odb::transaction mtx(_mysql->begin());
            auto rtx = _redis->transaction(false, false);
            
            //2. 通过视频ID，获取视频弹幕列表
            ssy_videoplayer_data::BarrageData bd(mtx);
            auto barrage_list = bd.list(vid);

            //3. 根据获取到的弹幕信息列表，构造返回值
            std::vector<api_message::BarrageInfo> result;
            for (auto& barrage : barrage_list) {
                api_message::BarrageInfo info;
                info.set_barrageid(barrage->barrage_id());
                info.set_videoid(barrage->video_id());
                info.set_userid(barrage->user_id());
                info.set_barragecontent(barrage->content());
                info.set_barragetime(barrage->time());
                result.push_back(info);
            }
            //4. 提交事务
            mtx.commit();
            return result;
        }catch (const vp_error::VPException &e) {
            ERR("获取弹幕列表失败: {}", e.what());
            throw;
        }catch (const std::exception &e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
    }

    void SvcData::checkVideo(const std::string& ssid, const std::string& vid, bool result) {
        try {
            //1. 初始化事务对象
            odb::transaction mtx(_mysql->begin());
            auto rtx = _redis->transaction(false, false);

            //2. 通过会话ID，获取会话信息，提取操作用户ID
            std::string cur_uid = getSessionUser(ssid, mtx, rtx);
            
            //3. 判断操作用户是否是管理员
            ssy_videoplayer_data::UserIdentifyRoleData uird(mtx, rtx, _del_sync);
            bool ret = uird.hasIdentify(cur_uid, ssy_videoplayer_data::IdentifyType::ADMIN);
            if (ret == false) {
                ERR("当前用户不是管理员: {}-{}", ssid, cur_uid);
                throw vp_error::VPException(vp_error::VpError::PERMISSION_DENIED);
            }
            
            //4. 判断该管理员是否是启用状态
            ssy_videoplayer_data::UserData ud(mtx, _redis, _del_sync);
            ret = ud.isEnable(cur_uid);
            if (ret == false) {
                ERR("当前用户不处于启用状态: {}-{}", ssid, cur_uid);
                throw vp_error::VPException(vp_error::VpError::PERMISSION_DENIED);
            }

            //5. 通过视频ID，从数据库获取视频信息
            ssy_videoplayer_data::VideoData vd(mtx, rtx, _cache_delete_sync);
            auto video = vd.getFromDB(vid);
            if (!video) {
                ERR("视频信息不存在: {}", vid);
                throw vp_error::VPException(vp_error::VpError::VIDEO_NOT_EXISTS);
            }
            
            //6. 更新视频信息（状态&审核用户）
            video->set_status(result? ssy_videoplayer_data::VideoStatus::ONLINE : ssy_videoplayer_data::VideoStatus::REJECT);
            video->set_auditor_uid(cur_uid);
            vd.update(video);

            //7. 若审核状态为通过，则向ES中新增视频信息（并初始化检索状态为true）
            if (result) {
                ssy_videoplayer_data::VideoSearchData vsd(_es_client);
                std::string desc = video->summary() ? video->summary().get() : "";
                vsd.insert(video->video_id(), video->title(), desc, true);

                ssy_videoplayer_data::VideoCatgoryTagData vctd(mtx);
                unsigned int catgory_id;
                std::vector<unsigned int> tag_ids;
                vctd.getCatgoryTags(vid, catgory_id, tag_ids);
                ssy_videoplayer_data::VideoIdListData vild(mtx, rtx, _cache_delete_sync);
                vild.syncPageListCache(video->video_id(), video->uploader_uid(), catgory_id, tag_ids);
            }

            //8. 提交事务
            mtx.commit();
        }catch (const vp_error::VPException &e) {
            ERR("视频审核失败: {}", e.what());
            throw;
        }catch (const std::exception &e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
    }
        
    void SvcData::onlineVideo(const std::string& ssid, const std::string& vid) {
        try {
            //1. 初始化事务对象
            odb::transaction mtx(_mysql->begin());
            auto rtx = _redis->transaction(false, false);

            //2. 通过会话ID，获取会话信息，提取操作用户ID
            std::string cur_uid = getSessionUser(ssid, mtx, rtx);
            
            //3. 判断操作用户是否是管理员
            ssy_videoplayer_data::UserIdentifyRoleData uird(mtx, rtx, _del_sync);
            bool ret = uird.hasIdentify(cur_uid, ssy_videoplayer_data::IdentifyType::ADMIN);
            if (ret == false) {
                ERR("当前用户不是管理员: {}-{}", ssid, cur_uid);
                throw vp_error::VPException(vp_error::VpError::PERMISSION_DENIED);
            }
            
            //4. 判断该管理员是否是启用状态
            ssy_videoplayer_data::UserData ud(mtx, _redis, _del_sync);
            ret = ud.isEnable(cur_uid);
            if (ret == false) {
                ERR("当前用户不处于启用状态: {}-{}", ssid, cur_uid);
                throw vp_error::VPException(vp_error::VpError::PERMISSION_DENIED);
            }
            
            //5. 通过视频ID，从数据库获取视频信息
            ssy_videoplayer_data::VideoData vd(mtx, rtx, _cache_delete_sync);
            auto video = vd.getFromDB(vid);
            if (!video) {
                ERR("视频信息不存在: {}", vid);
                throw vp_error::VPException(vp_error::VpError::VIDEO_NOT_EXISTS);
            }
            //6. 更新视频信息（状态）
            video->set_status(ssy_videoplayer_data::VideoStatus::ONLINE);
            vd.update(video);
            
            //7. 将ES中视频的检索状态值为true
            ssy_videoplayer_data::VideoSearchData vsd(_es_client);
            std::string desc = video->summary() ? video->summary().get() : "";
            vsd.update(video->video_id(), video->title(), desc, true);

            // 更新缓存中的视频ID列表
            ssy_videoplayer_data::VideoCatgoryTagData vctd(mtx);
            unsigned int catgory_id;
            std::vector<unsigned int> tag_ids;
            vctd.getCatgoryTags(vid, catgory_id, tag_ids);
            ssy_videoplayer_data::VideoIdListData vild(mtx, rtx, _cache_delete_sync);
            vild.syncPageListCache(video->video_id(), video->uploader_uid(), catgory_id, tag_ids);

            //8. 提交事务
            mtx.commit();
        }catch (const vp_error::VPException &e) {
            ERR("视频上架失败: {}", e.what());
            throw;
        }catch (const std::exception &e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
    }

    void SvcData::offlineVideo(const std::string& ssid, const std::string& vid) {
        try {
            //1. 初始化事务对象
            odb::transaction mtx(_mysql->begin());
            auto rtx = _redis->transaction(false, false);

            //2. 通过会话ID，获取会话信息，提取操作用户ID
            std::string cur_uid = getSessionUser(ssid, mtx, rtx);
            
            //3. 判断操作用户是否是管理员
            ssy_videoplayer_data::UserIdentifyRoleData uird(mtx, rtx, _del_sync);
            bool ret = uird.hasIdentify(cur_uid, ssy_videoplayer_data::IdentifyType::ADMIN);
            if (ret == false) {
                ERR("当前用户不是管理员: {}-{}", ssid, cur_uid);
                throw vp_error::VPException(vp_error::VpError::PERMISSION_DENIED);
            }
            
            //4. 判断该管理员是否是启用状态
            ssy_videoplayer_data::UserData ud(mtx, _redis, _del_sync);
            ret = ud.isEnable(cur_uid);
            if (ret == false) {
                ERR("当前用户不处于启用状态: {}-{}", ssid, cur_uid);
                throw vp_error::VPException(vp_error::VpError::PERMISSION_DENIED);
            }
            
            //5. 通过视频ID，从数据库获取视频信息
            ssy_videoplayer_data::VideoData vd(mtx, rtx, _cache_delete_sync);
            auto video = vd.getFromDB(vid);
            if (!video) {
                ERR("视频信息不存在: {}", vid);
                throw vp_error::VPException(vp_error::VpError::VIDEO_NOT_EXISTS);
            }
            
            //6. 更新视频信息（状态）
            video->set_status(ssy_videoplayer_data::VideoStatus::OFFLINE);
            vd.update(video);

            //7. 将ES中视频的检索状态值为false
            ssy_videoplayer_data::VideoSearchData vsd(_es_client);
            std::string desc = video->summary() ? video->summary().get() : "";
            vsd.update(video->video_id(), video->title(), desc, false);
            
            ssy_videoplayer_data::VideoCatgoryTagData vctd(mtx);
            unsigned int catgory_id;
            std::vector<unsigned int> tag_ids;
            vctd.getCatgoryTags(vid, catgory_id, tag_ids);
            ssy_videoplayer_data::VideoIdListData vild(mtx, rtx, _cache_delete_sync);
            vild.syncPageListCache(video->video_id(), video->uploader_uid(), catgory_id, tag_ids);

            //8. 提交事务
            mtx.commit();
        }catch (const vp_error::VPException &e) {
            ERR("视频下架失败: {}", e.what());
            throw;
        }catch (const std::exception &e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
    }

    std::vector<api_message::VideoInfo> SvcData::getDetailVideoList(std::vector<std::string>& vid_list, odb::transaction& mtx, sw::redis::Transaction& rtx) {
        std::vector<api_message::VideoInfo> result;

        // 根据视频id列表获取视频列表
        ssy_videoplayer_data::VideoData vd(mtx, rtx, _cache_delete_sync);
        auto video_list = vd.list(vid_list);

        //若列表不为空，则获取相关用户信息
        std::unordered_set<std::string> uids;
        for (auto& it : video_list) {
            uids.insert(it.second->uploader_uid());
        }

        ssy_videoplayer_data::UserData ud(mtx, _redis, _del_sync);
        auto user_list = ud.getListById(uids);

        // 组织响应进行返回
        for (auto& vid: vid_list) {
            auto video = video_list[vid];
            if (user_list.find(video->uploader_uid()) == user_list.end()) {
                WRN("未找到用户信息: {}", video->uploader_uid());
                continue;
            }
            auto user = user_list[video->uploader_uid()];

            //获取视频统计数据
            ssy_videoplayer_data::VideoCountData vcd(mtx, rtx, _cache_delete_sync);
            auto count = vcd.getCount(vid);
            if (!count) {
                WRN("未找到视频统计信息: {}", vid);
                continue;
            }
            
            //获取视频分类标签信息
            ssy_videoplayer_data::VideoCatgoryTagData vctd(mtx);
            unsigned int catgory_id;
            std::vector<unsigned int> tag_ids;
            vctd.getCatgoryTags(vid, catgory_id, tag_ids);
            
            api_message::VideoInfo info;
            info.set_videoid(video->video_id());
            info.set_userid(video->uploader_uid());
            if (user->avatar()){
                info.set_useravatarid(user->avatar().get());
            }
            info.set_nickname(user->nickname());
            info.set_videotype(catgory_id);
            for (auto &tag_id : tag_ids) { 
                info.add_videotag(tag_id); 
            }
            info.set_videofileid(video->video_fid());
            info.set_photofileid(video->cover_fid());
            info.set_likecount(count->like_count);
            info.set_playcount(count->play_count);
            info.set_videosize(video->size());
            if (video->summary()){
                info.set_videodesc(video->summary().get());
            }
            info.set_videotitle(video->title());
            info.set_videoduration(video->duration());
            info.set_videouptime(boost::posix_time::to_simple_string(video->upload_time()));
            info.set_videostatus((int)video->status());
            result.push_back(info);
        }
        return result;
    }

    std::vector<api_message::VideoInfo> SvcData::getUserPageList(const std::string& ssid, const std::optional<std::string>& uid, size_t page, size_t count) {
        std::vector<api_message::VideoInfo> result;
        try {
            //1. 初始化事务对象
            odb::transaction mtx(_mysql->begin());
            auto rtx = _redis->transaction(false, false);

            //2. 通过会话ID，获取会话信息，提取操作用户ID
            std::string cur_uid = getSessionUser(ssid, mtx, rtx);

            //3. 判断用户ID是否存在，若不存在，则使用操作用户ID
            std::string target_uid = uid? *uid : cur_uid;

            //4. 通过用户ID，获取用户视频ID列表
            ssy_videoplayer_data::VideoIdListData vild(mtx, rtx, _cache_delete_sync);
            DBG("获取用户视频列表：{} - {} - {}", target_uid, page, count);
            auto vid_list = vild.getUserPageList(target_uid, page, count);

            //5. 获取详细视频信息列表
            result = getDetailVideoList(vid_list, mtx, rtx);

            //8. 提交事务
            mtx.commit();

            return result;
        }catch (const vp_error::VPException &e) {
            ERR("获取用户视频列表失败: {}", e.what());
            throw;
        }catch (const std::exception &e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
    }

    std::vector<api_message::VideoInfo> SvcData::getMainPageList(size_t page, size_t count) {
        std::vector<api_message::VideoInfo> result;
        try {
            //1. 初始化事务对象
            odb::transaction mtx(_mysql->begin());
            auto rtx = _redis->transaction(false, false);
            
            //4. 通过用户ID，获取用户视频ID列表
            ssy_videoplayer_data::VideoIdListData vild(mtx, rtx, _cache_delete_sync);
            auto vid_list = vild.getMainPageList(page, count);

            //5. 获取详细视频信息列表
            result = getDetailVideoList(vid_list, mtx, rtx);

            //8. 提交事务
            mtx.commit();
            return result;
        }catch (const vp_error::VPException &e) {
            ERR("获取主页视频列表失败: {}", e.what());
            throw;
        }catch (const std::exception &e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
    }

    std::vector<api_message::VideoInfo> SvcData::getCatgoryPageList(unsigned int catgory_id, size_t page, size_t count) {
        std::vector<api_message::VideoInfo> result;
        try {
            //1. 初始化事务对象
            odb::transaction mtx(_mysql->begin());
            auto rtx = _redis->transaction(false, false);

            //2. 通过分类ID，获取分类视频ID列表
            ssy_videoplayer_data::VideoIdListData vild(mtx, rtx, _cache_delete_sync);
            auto vid_list = vild.getCatgoryPageList(catgory_id, page, count);
            
            //3. 获取详细视频信息列表
            result = getDetailVideoList(vid_list, mtx, rtx);

            //4. 提交事务
            mtx.commit();
            return result;
        }catch (const vp_error::VPException &e) {
            ERR("获取分类视频列表失败: {}", e.what());
            throw;
        }catch (const std::exception &e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
    }

    std::vector<api_message::VideoInfo> SvcData::getTagPageList(unsigned int tag_id, size_t page, size_t count) {
        std::vector<api_message::VideoInfo> result;
        try {
            //1. 初始化事务对象
            odb::transaction mtx(_mysql->begin());
            auto rtx = _redis->transaction(false, false);

            //2. 通过标签ID，获取标签视频ID列表
            ssy_videoplayer_data::VideoIdListData vild(mtx, rtx, _cache_delete_sync);
            auto vid_list = vild.getTagPageList(tag_id, page, count);

            //3. 获取详细视频信息列表
            result = getDetailVideoList(vid_list, mtx, rtx);

            //4. 提交事务
            mtx.commit();
            return result;
        }catch (const vp_error::VPException &e) {
            ERR("获取标签视频列表失败: {}", e.what());
            throw;
        }catch (const std::exception &e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
    }

    std::vector<api_message::VideoInfo> SvcData::getSearchPageList(const std::string& search_key, size_t page, size_t count) {
        std::vector<api_message::VideoInfo> result;
        try {
            //1. 初始化事务对象
            odb::transaction mtx(_mysql->begin());
            auto rtx = _redis->transaction(false, false);
            
            //2. 通过关键字，获取关键字视频ID列表
            ssy_videoplayer_data::VideoSearchData vsd(_es_client);
            auto vid_list = vsd.search(search_key, page, count);
            
            //3. 获取详细视频信息列表
            result = getDetailVideoList(vid_list, mtx, rtx);
            //4. 提交事务
            mtx.commit();
            return result;
        }catch (const vp_error::VPException &e) {
            ERR("获取关键字视频列表失败: {}", e.what());
            throw;
        }catch (const std::exception &e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
    }
        
    std::vector<api_message::VideoInfo> SvcData::getStatusPageList(ssy_videoplayer_data::VideoStatus status, size_t page, size_t count, size_t *total) {
        std::vector<api_message::VideoInfo> result;
        try {
            //1. 初始化事务对象
            odb::transaction mtx(_mysql->begin());
            auto rtx = _redis->transaction(false, false);
            
            //2. 通过状态，获取状态视频ID列表
            ssy_videoplayer_data::VideoIdListData vild(mtx, rtx, _cache_delete_sync);
            auto video_list = vild.getStatusPageList(status, page, count);
            
            //3. 若列表不为空，则获取相关用户信息
            std::unordered_set<std::string> uids;
            for (auto &video : video_list->videos) {
                uids.insert(video->uploader_uid());
                if (video->auditor_uid()) {
                    uids.insert(video->auditor_uid().get());
                }
            }
            ssy_videoplayer_data::UserData ud(mtx, _redis, _del_sync);
            auto user_list = ud.getListById(uids);
            
            //4. 组织响应进行返回
            for (auto& video: video_list->videos) {
                //获取用户信息
                ssy_videoplayer_data::User::ptr upload_user, auditor_user;
                if (user_list.find(video->uploader_uid()) == user_list.end()) {
                    WRN("未找到上传者信息: {}", video->uploader_uid());
                    continue;
                }
                upload_user = user_list[video->uploader_uid()];
                if (video->auditor_uid()) {
                    if (user_list.find(video->auditor_uid().get()) == user_list.end()) {
                        WRN("未找到审核员信息: {}", video->auditor_uid().get());
                        continue;
                    }
                    auditor_user = user_list[video->auditor_uid().get()];
                }
                //获取视频统计数据
                ssy_videoplayer_data::VideoCountData vcd(mtx, rtx, _cache_delete_sync);
                auto count = vcd.getCount(video->video_id());
                if (!count) {
                    WRN("未找到视频统计信息: {}", video->video_id());
                    continue;
                }
                //获取视频分类标签信息
                ssy_videoplayer_data::VideoCatgoryTagData vctd(mtx);
                unsigned int catgory_id;
                std::vector<unsigned int> tag_ids;
                vctd.getCatgoryTags(video->video_id(), catgory_id, tag_ids);

                api_message::VideoInfo info;
                info.set_videoid(video->video_id());
                info.set_userid(video->uploader_uid());
                if (upload_user->avatar()){
                    info.set_useravatarid(upload_user->avatar().get());
                }
                info.set_nickname(upload_user->nickname());
                info.set_videotype(catgory_id);
                for (auto& tag_id : tag_ids) { 
                    info.add_videotag(tag_id); 
                }
                info.set_videofileid(video->video_fid());
                info.set_photofileid(video->cover_fid());
                info.set_likecount(count->like_count);
                info.set_playcount(count->play_count);
                info.set_videosize(video->size());
                if (video->summary()){
                    info.set_videodesc(video->summary().get());
                }
                info.set_videotitle(video->title());
                info.set_videoduration(video->duration());
                info.set_videouptime(boost::posix_time::to_simple_string(video->upload_time()));
                info.set_videostatus((int)video->status());
                if (auditor_user) {
                    info.set_checkerid(auditor_user->user_id());
                }
                if (auditor_user && auditor_user->avatar()) {
                    info.set_checkeravatar(auditor_user->avatar().get());
                }
                if (auditor_user && auditor_user->bakname()) {
                    info.set_checkername(auditor_user->bakname().get());
                }

                result.push_back(info);
            }

            *total = video_list->total;
            
            //8. 提交事务
            mtx.commit();

            return result;
        }catch (const vp_error::VPException &e) {
            ERR("获取状态视频列表失败: {}", e.what());
            throw;
        }catch (const std::exception &e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
    }

    void SvcData::deleteSync(std::shared_ptr<sw::redis::Redis> redis, const char* body, size_t len) {
        api_message::DeleteCacheMsg message;
        if(!message.ParseFromArray(body, len)) {
            ERR("队列消息反序列化失败!");
            return;
        }
        int sz = message.key_size();
        for (int i = 0; i < sz; i++) {
            std::string key = message.key(i);
            redis->del(key);
            DBG("收到缓存同步的延迟消息: {}", key);
        }
    }

    void SvcData::cacheToDBSync(std::shared_ptr<sw::redis::Redis> redis, std::shared_ptr<odb::database> mysql, ssy_videoplayer_data::CacheSync::ptr del_cache, const char* body, size_t len) {
        api_message::CacheToDBMsg message;
        if(!message.ParseFromArray(body, len)) {
            ERR("队列消息反序列化失败!");
            return;
        }
        int sz = message.video_id_size();
        for (int i = 0; i < sz; i++) {
            std::string video_id = message.video_id(i);
            DBG("收到缓存同步到数据库的延迟消息: {}", video_id);
            ssy_videoplayer_data::VideoCountData::syncCacheToDB(video_id, mysql, redis, del_cache);
        }
    }
}