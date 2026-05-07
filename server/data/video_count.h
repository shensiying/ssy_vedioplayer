#include "cache_sync.h"
#include <ssy_scaffold/odb.h>
#include <ssy_scaffold/redis.h>
#include <ssy_scaffold/mq.h>
#include <ssy_scaffold/log.h>
#include <ssy_scaffold/util.h>
#include "../common/error.h"

#include "data.h"
#include <data-odb.hxx>

namespace ssy_videoplayer_data{
    class VideoCountData{
        public:
            using ptr = std::shared_ptr<VideoCountData>;

            VideoCountData(odb::transaction& mtx, sw::redis::Transaction &rtx, CacheSync::ptr& cache_sync);
            VideoCount::ptr getCount(const std::string& vid);
            // count时要增加/减少的数据，而不是要设置的数据
            void updateVideoPlayCount(const std::string& vid, int count);
            void updateVideoLikeCount(const std::string& vid, int count);

            //需要向外提供一个 将缓存统计数据同步到数据库的操作接口
            static void syncCacheToDB(const std::string& vid, 
                                    const std::shared_ptr<odb::database> &mysql,
                                    const std::shared_ptr<sw::redis::Redis> &redis,
                                    const CacheSync::ptr& delete_sync);

        private:
            void updatePlayCountToCache(const std::string& vid, int count);
            void updateLikeCountToCache(const std::string& vid, int count);
            VideoCount::ptr getCountFromDB(const std::string& vid);
            VideoCount::ptr getCountFromCache(const std::string& vid);
            void insertCountToCache(const std::string& vid, VideoCount::ptr& count);
            void removeCountFromCache(const std::string& vid);
            void syncCache(const std::string& vid);
            static std::string getCacheKey(const std::string& vid);

        private:
            static const std::string _cache_prefix;
            static const std::string _key_play_count;
            static const std::string _key_like_count;
            odb::database& _mysql;
            sw::redis::Transaction& _redis_rtx;
            sw::redis::Redis _redis;
            CacheSync::ptr _cache_sync;
    };
}