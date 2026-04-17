#pragma once
#include <ssy_scaffold/odb.h>
#include <ssy_scaffold/redis.h>
#include <ssy_scaffold/mq.h>
#include <ssy_scaffold/log.h>
#include <ssy_scaffold/util.h>
#include "../common/error.h"

#include "data.h"
#include "data-odb.hxx"

namespace ssy_videoplayer_data {
    class FollowData {
        public:
            using ptr = std::shared_ptr<FollowData>;
            FollowData(odb::transaction& mtx);

            void insert(const std::string& follower_uid, const std::string& followed_uid);
            void remove(const std::string& follower_uid, const std::string& followed_uid);
            bool judge(const std::string& follower_uid, const std::string& followed_uid);

        private:
            odb::database& _mysql;
    };
}