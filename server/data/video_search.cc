#include "video_search.h"

namespace ssy_videoplayer_data {

    const std::string VideoSearchData::_index_name = "video";     // 索引名称
    const float VideoSearchData::_title_boost = 3.0;              // 标题权重
    const float VideoSearchData::_desc_boost = 1.0;               // 描述权重
    const std::string VideoSearchData::_key_video_id = "videoId";
    const std::string VideoSearchData::_key_video_title = "videoTitle";
    const std::string VideoSearchData::_key_video_desc = "videoDesc";
    const std::string VideoSearchData::_key_video_status = "videoStatus";
    
    VideoSearchData::VideoSearchData(const ssy_elastic::ESClient::ptr& es_client) 
        :_es_client(es_client){}

    void VideoSearchData::init(const ssy_elastic::ESClient::ptr& es_client) {
        ssy_elastic::Indexer indexer(_index_name);  // 创建索引
        indexer.tokenizer("ikmax");                 // 设置分词器
        
        indexer.field(_key_video_id)->type("keyword");      // keyword类型，不进行分词处理
        indexer.field(_key_video_status)->type("boolean");
        
        auto video_title = indexer.field(_key_video_title);
        video_title->type("text");
        video_title->analyzer("ikmax");
        video_title->boost(_title_boost);

        auto video_desc = indexer.field(_key_video_desc);
        video_desc->type("text");
        video_desc->analyzer("ikmax");
        video_desc->boost(_desc_boost);
        bool ret = es_client->create(indexer);
        if (ret == false) {
            ERR("创建视频检索索引失败!");
            abort();
        }
        DBG("创建视频搜索索引成功!");
    }

    void VideoSearchData::insert(const std::string& vid, const std::string& title, const std::string& desc, bool status) {
        ssy_elastic::Inserter inserter(_index_name, vid);
        inserter.add(_key_video_id, vid);
        inserter.add(_key_video_title, title);
        inserter.add(_key_video_desc, desc);
        inserter.add(_key_video_status, status);
        auto res = _es_client->insert(inserter);
        if (res == false) {
            ERR("向ES中新增视频信息失败!");
            throw vp_error::VPException(vp_error::VpError::ELASTIC_OP_ERROR);
        }
    }

    void VideoSearchData::update(const std::string& vid, const std::string& title, const std::string& desc, bool status) {
        ssy_elastic::Inserter inserter(_index_name, vid);
        inserter.add(_key_video_id, vid);
        inserter.add(_key_video_title, title);
        inserter.add(_key_video_desc, desc);
        inserter.add(_key_video_status, status);
        auto res = _es_client->insert(inserter);
        if (res == false) {
            ERR("向ES中更新视频信息失败!");
            throw vp_error::VPException(vp_error::VpError::ELASTIC_OP_ERROR);
        }
    }
    
    void VideoSearchData::remove(const std::string& vid) {
        ssy_elastic::Deleter deleter(_index_name, vid);
        auto res = _es_client->remove(deleter);
        if (res == false) {
            WRN("从ES中删除视频信息失败!");
        }
    }

    void VideoSearchData::remove() {
        auto res = _es_client->remove(_index_name);
        if (res == false) {
            WRN("从ES中删除视频信息索引失败!");
        }
    }
    
    std::vector<std::string> VideoSearchData::search(const std::string& key, size_t page, size_t count) {
        ssy_elastic::Searcher searcher(_index_name);
        auto query = searcher.query();
        auto must = query->must();

        // 多字段匹配查询, 同时在 videoTitle 和 videoDesc 两个字段中搜索关键词
        auto mm = query->must()->multi_match();   
        mm->appendField(_key_video_title);
        mm->appendField(_key_video_desc);
        mm->setQuery(key);

        // 只查询正常状态的视频
        query->must_not()->term(_key_video_status)->setValue(false);

        // 分页查询
        searcher.from(page * count);
        searcher.size(count);
        auto res = _es_client->search(searcher);
        if (!res) {
            ERR("从ES中搜索视频信息失败!");
            throw vp_error::VPException(vp_error::VpError::ELASTIC_OP_ERROR);
        }

        std::vector<std::string> result;
        if (!res || (*res).isNull() == true) {
            if (!res) {
                ERR("从ES中搜索视频信息失败!");
            }else {
                ERR("检索结果为空: {}", *ssy_util::JsonUtil::serialize(*res));
            }
            return result;
        }
        if ((*res).isArray() == false) {
            throw vp_error::VPException(vp_error::VpError::ELASTIC_OP_ERROR);
        }

        const Json::Value& videos = *res;
        int sz = videos.size();
        for (int i = 0; i < sz; i++) {
            result.push_back(videos[i][_key_video_id].asString());
        }
        return result;
    }
}