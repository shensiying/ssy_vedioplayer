#pragma once

#include <ssy_scaffold/odb.h>
#include <ssy_scaffold/redis.h>
#include <ssy_scaffold/mq.h>
#include <ssy_scaffold/log.h>
#include <ssy_scaffold/util.h>
#include "../common/error.h"
#include "../common/sync.h"
#include "data.h"
#include <data-odb.hxx>

namespace ssy_videoplayer_data{

    class VideoIdListData {
        public:
            using ptr = std::shared_ptr<VideoIdListData>;

            VideoIdListData(odb::transaction& mtx, sw::redis::Transaction& rtx, const vp_sync::CacheSync::ptr& sync);
            std::vector<std::string> getMainPageList(size_t page, size_t count);
            std::vector<std::string> getUserPageList(const std::string& uid, size_t page, size_t count);
            std::vector<std::string> getCatgoryPageList(unsigned int catgory_type, size_t page, size_t count);
            std::vector<std::string> getTagPageList(unsigned int tag_type, size_t page, size_t count);
            StatusVideoList::ptr getStatusPageList(VideoStatus status, size_t page, size_t count);
            void syncPageListCache(const std::string& vid, const std::string& uid, unsigned int catgory_type, std::vector<unsigned int> tag_type);

        private:
            std::string getMainPageKey();
            std::string getUserPageKey(const std::string& uid);
            std::string getCatgoryPageKey(unsigned int catgory_type);
            std::string getTagPageKey(unsigned int tag_type);

            //删除缓存，并发布延迟删除消息
            void syncCache(const std::string& key); 

            std::vector<VideoMainIdList> getMainPageListFromDB();
            std::vector<VideoMainIdList> getMainPageListFromDB(size_t page, size_t count);
            void insertMainPageListToCache(const std::vector<VideoMainIdList>& list);
            std::vector<std::string> getMainPageListFromCache(size_t page, size_t count);

            // 同步缓存 当一个视频数据被改变的时候，就需要改变这个视频所在的缓存
            void syncMainPageCache(const std::string& video_id);                              
            void syncUserPageCache(const std::string& uid, const std::string& video_id);       
            void syncCatgoryPageCache(unsigned int catgory_type, const std::string& video_id); 
            void syncTagPageCache(unsigned int tag_type, const std::string& video_id);         

            // 从数据库获取数据 默认是1000条 不是默认就分页查询
            std::vector<VideoUserPlayIdList> getUserPageListFromDB(const std::string& uid);
            std::vector<VideoCatgoryPlayIdList> getCatgoryPageListFromDB(unsigned int catgory_type);
            std::vector<VideoCatgoryPlayIdList> getCatgoryPageListFromDB(unsigned int catgory_type, size_t page, size_t count);
            std::vector<VideoTagPlayIdList> getTagPageListFromDB(unsigned int tag_type);
            std::vector<VideoTagPlayIdList> getTagPageListFromDB(unsigned int tag_type, size_t page, size_t count);
            StatusVideoList::ptr getStatusPageListFromDB(VideoStatus status, size_t page, size_t count);

            // 插入缓存
            void insertUserPageListToCache(const std::string& uid, const std::vector<VideoUserPlayIdList>& list);
            void insertCatgoryPageListToCache(unsigned int catgory_type, const std::vector<VideoCatgoryPlayIdList>& list);
            void insertTagPageListToCache(unsigned int tag_type, const std::vector<VideoTagPlayIdList>& list);

            // 从缓存获取视频ID列表
            std::vector<std::string> getUserPageListFromCache(const std::string& uid, size_t page, size_t count);
            std::vector<std::string> getCatgoryPageListFromCache(unsigned int catgory_type, size_t page, size_t count);
            std::vector<std::string> getTagPageListFromCache(unsigned int tag_type, size_t page, size_t count);

        private:
            static const size_t _list_cache_size;
            static const size_t _expire_time;
            static const std::string _key_main_page_list;
            static const std::string _key_user_page_list_prefix;
            static const std::string _key_catgory_page_list_prefix;
            static const std::string _key_tag_page_list_prefix;
            odb::database& _mysql;
            sw::redis::Redis _redis;
            vp_sync::CacheSync::ptr _cache_sync;
    };
}