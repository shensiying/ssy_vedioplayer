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

    class VideoCatgoryTagData {
        public:
            using ptr = std::shared_ptr<VideoCatgoryTagData>;

            VideoCatgoryTagData(odb::transaction& mtx);
            void insert(const std::string& vid, unsigned int cid, unsigned int tid);
            void remove(const std::string& vid);

            // 从数据库获取视频分类标签关系
            void getCatgoryTags(const std::string& vid, unsigned int& cid, std::vector<unsigned int>& tags);

        private:
            odb::database &_mysql;
    };

}