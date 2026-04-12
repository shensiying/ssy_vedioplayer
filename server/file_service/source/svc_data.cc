#include "svc_data.h"

namespace svc_file {

    SvcData::SvcData(const ssy_odb::mysql_settings &ms, 
                    const ssy_redis::redis_settings &rs,
                    const ssy_mq::MQClient::ptr &mq) {
        _mysql = ssy_odb::DBFactory::mysql(ms);
        _redis = ssy_redis::RedisFactory::create(rs);
        _cache_sync = ssy_videoplayer_data::RemoveCacheFactory::create(mq, _redis);
    }

    std::optional<std::string> SvcData::getSessionUser(const std::string &session_id) {
        try {
            odb::transaction mtx(_mysql->begin());
            auto &m = mtx.database();
            auto rtx = _redis->transaction(false, false);
            auto r = rtx.redis();
            ssy_videoplayer_data::SessionData tbl_session(m, r, _cache_sync);
            auto ss = tbl_session.selectBySid("session_id_1");
            mtx.commit();
            if (ss) return *ss->user_id();
        }catch (std::exception &e) {
            ERR("获取session:{}信息异常: {}", session_id, e.what());
        }
        return std::optional<std::string>();
    }
        
    bool SvcData::newFileMeta(ssy_videoplayer_data::File& file) {
        try {
            odb::transaction mtx(_mysql->begin());
            auto &m = mtx.database();
            ssy_videoplayer_data::FileData tbl_file(mtx);
            tbl_file.insert(file);
            mtx.commit();
        }catch (std::exception& e) {
            ERR("新增文件信息异常: {}", e.what());
            return false;
        }
        return true;
    }

    bool SvcData::removeFileMeta(const std::string& file_id) {
        try {
            odb::transaction mtx(_mysql->begin());
            auto &m = mtx.database();
            ssy_videoplayer_data::FileData tbl_file(mtx);
            tbl_file.remove(file_id);
            mtx.commit();
            return true;
        } catch (std::exception& e) {
            ERR("删除文件信息异常: {}", e.what());
        }
        return false;
    }

    ssy_videoplayer_data::File::ptr SvcData::getFileMeta(const std::string& file_id) {
        try {
            odb::transaction mtx(_mysql->begin());
            auto &m = mtx.database();
            ssy_videoplayer_data::FileData tbl_file(mtx);
            auto file = tbl_file.selectById(file_id);
            mtx.commit();
            return file;
        }catch (std::exception& e) {
            ERR("查询文件信息异常: {}", e.what());
        }
        return nullptr;
    }
}