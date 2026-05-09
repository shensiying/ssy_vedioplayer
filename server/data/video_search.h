#pragma once
#include <ssy_scaffold/log.h>
#include <ssy_scaffold/util.h>
#include <ssy_scaffold/elastic.h>
#include "../common/error.h"

#include "data.h"
#include <data-odb.hxx>

namespace ssy_videoplayer_data {
    class VideoSearchData {
        public:
            using ptr = std::shared_ptr<VideoSearchData>;

            //构造函数中不要忘了创建索引
            VideoSearchData(const ssy_elastic::ESClient::ptr& es_client);
            static void init(const ssy_elastic::ESClient::ptr& es_client);
            void insert(const std::string& vid, const std::string& title, const std::string& desc, bool status);
            void update(const std::string& vid, const std::string& title, const std::string& desc, bool status);
            void remove(const std::string& vid);
            void remove();
            std::vector<std::string> search(const std::string& key, size_t page, size_t count);

        private:
            static const std::string _index_name;     // 索引名称
            static const float _title_boost;          // 标题权重
            static const float _desc_boost;           // 描述权重
            static const std::string _key_video_id;
            static const std::string _key_video_title;
            static const std::string _key_video_desc;
            static const std::string _key_video_status;
            ssy_elastic::ESClient::ptr _es_client;
    };
}