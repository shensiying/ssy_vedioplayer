#pragma once 

#include <cache_sync.h>
#include <barrage.h>
#include <video_catgory_tag.h>
#include <video_count.h>
#include <video_idlist.h>
#include <video_like.h>
#include <video_search.h>
#include <video.h>
#include <session.h>
#include <user_identify_role.h>
#include <user_count.h>
#include <user.h>

#include <base.pb.h>
#include <message.pb.h>

namespace svc_video {

    class SvcData {
        public:
            using ptr = std::shared_ptr<SvcData>;
            SvcData(const std::shared_ptr<sw::redis::Redis>& redis, 
                    const std::shared_ptr<odb::database>& mysql,
                    const ssy_elastic::ESClient::ptr& es_client,
                    const ssy_videoplayer_data::CacheSync::ptr& cache_to_db_sync,
                    const ssy_videoplayer_data::CacheSync::ptr& cache_delete_sync,
                    const ssy_videoplayer_data::RemoveCache::ptr& del_sync,
                    const ssy_mq::Publisher::ptr& del_file_publisher,
                    const ssy_mq::Publisher::ptr& transcode_publisher);

            void newVideo(const std::string& ssid, const api_message::NewVideoInfo& info);
            void delVideo(const std::string& ssid, const std::string& vid);
            bool judgeLike(const std::string& ssid, const std::string& vid);
            void likeVideo(const std::string& ssid, const std::string& vid);
            void playVideo(const std::string& ssid, const std::string& vid);
            void newBarrage(const std::string& ssid, const api_message::BarrageInfo& info);
            std::vector<api_message::BarrageInfo> getBarrage(const std::string& ssid, const std::string& vid);
            void checkVideo(const std::string& ssid, const std::string& vid, bool result);
            void onlineVideo(const std::string& ssid, const std::string& vid);
            void offlineVideo(const std::string& ssid, const std::string& vid);

            std::vector<api_message::VideoInfo> getUserPageList(const std::string& ssid, const std::optional<std::string>& uid, size_t page, size_t count);
            std::vector<api_message::VideoInfo> getMainPageList(size_t page, size_t count);
            std::vector<api_message::VideoInfo> getCatgoryPageList(unsigned int catgory_id, size_t page, size_t count);
            std::vector<api_message::VideoInfo> getTagPageList(unsigned int tag_id, size_t page, size_t count);
            
            std::vector<api_message::VideoInfo> getSearchPageList(const std::string& search_key, size_t page, size_t count);
            std::vector<api_message::VideoInfo> getStatusPageList(ssy_videoplayer_data::VideoStatus status, size_t page, size_t count, size_t* total);
            
            static void deleteSync(std::shared_ptr<sw::redis::Redis> redis, const char* body, size_t len);
            static void cacheToDBSync(std::shared_ptr<sw::redis::Redis> redis, std::shared_ptr<odb::database> mysql, ssy_videoplayer_data::CacheSync::ptr del_cache, const char* body, size_t len);

        private:
            std::string getSessionUser(const std::string &ssid, odb::transaction &mtx, sw::redis::Transaction &rtx);
            std::vector<api_message::VideoInfo> getDetailVideoList(std::vector<std::string>& vid_list, odb::transaction& mtx, sw::redis::Transaction& rtx);

        private:
            const int _uuid_length = 16;
            std::shared_ptr<sw::redis::Redis> _redis;
            std::shared_ptr<odb::database> _mysql;
            ssy_elastic::ESClient::ptr _es_client;
            ssy_videoplayer_data::CacheSync::ptr _cache_to_db_sync;     // 视频缓存同步到数据库
            ssy_videoplayer_data::CacheSync::ptr _cache_delete_sync;    // 视频缓存删除
            ssy_videoplayer_data::RemoveCache::ptr _del_sync;
            ssy_mq::Publisher::ptr _del_file_publisher;
            ssy_mq::Publisher::ptr _transcode_publisher;
    };

}