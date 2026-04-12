#pragma once
#include "../../data/file.h"
#include "../../data/session.h"
#include "../../data/remove_cache.h"



namespace svc_file {
    class SvcData {
        public:
            using ptr = std::shared_ptr<SvcData>;
            SvcData(const ssy_odb::mysql_settings& ms, 
                    const ssy_redis::redis_settings& rs,
                    const ssy_mq::MQClient::ptr& mq);

            std::optional<std::string> getSessionUser(const std::string& session_id);
            bool newFileMeta(ssy_videoplayer_data::File& file);
            bool removeFileMeta(const std::string& file_id);
            ssy_videoplayer_data::File::ptr getFileMeta(const std::string& file_id);
        
            private:
            std::shared_ptr<sw::redis::Redis> _redis;
            std::shared_ptr<odb::database> _mysql;
            ssy_videoplayer_data::RemoveCache::ptr _cache_sync;
    };
}