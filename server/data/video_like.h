#pragma once
#include <ssy_scaffold/odb.h>
#include <ssy_scaffold/redis.h>
#include <ssy_scaffold/mq.h>
#include <ssy_scaffold/log.h>
#include <ssy_scaffold/util.h>
#include "../common/error.h"

#include "data.h"
#include <data-odb.hxx>

namespace ssy_videoplayer_data{
    class VideoLikeData {
        public:
            using ptr = std::shared_ptr<VideoLikeData>;

            VideoLikeData(odb::transaction &mtx);
            void insert(const std::string& vid, const std::string& uid);
            void cancel(const std::string& vid, const std::string& uid);
            void remove(const std::string& vid);
            bool judge(const std::string& vid, const std::string& uid);

        private:
            odb::database& _mysql;
    };
}

