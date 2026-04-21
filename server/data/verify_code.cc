#include "verify_code.h"

namespace ssy_videoplayer_data {

    const size_t VerifyCodeData::_expire_time = 300;
    const std::string VerifyCodeData::_prefix = "verify_code_";
    const std::string VerifyCodeData::_key_ssid = "sessionId";
    const std::string VerifyCodeData::_key_cid = "codeId";
    const std::string VerifyCodeData::_key_code = "verifyCode";
    const std::string VerifyCodeData::_key_email = "email";
    
    VerifyCodeData::VerifyCodeData(const std::shared_ptr<sw::redis::Redis>& redis) 
        : _redis(redis)
    {}

    void VerifyCodeData::insert(const std::string& cid, const std::string& ssid, const std::string &code, const std::string& email){
        
        try{
            auto rtx = _redis->transaction(false, false);
            auto redis = rtx.redis();
            // 组织缓存key
            std::string key = getCacheKey(cid);
            // 组织缓存数据
            std::unordered_map<std::string, std::string> mp;
            mp[_key_ssid] = ssid;
            mp[_key_cid] = cid;
            mp[_key_code] = code;
            mp[_key_email] = email;
            // 想缓存插入数据
            redis.hmset(key, mp.begin(), mp.end());
            // 设置缓存过期时间
            redis.expire(key, _expire_time + ssy_util::Random::number(0, _expire_time));
        }catch (const vp_error::VPException& e) {
            ERR("向缓存添加验证码失败: {}-{}-{}", ssid, code, e.what());
            throw vp_error::VPException(vp_error::VpError::REDIS_OP_FAILED);
        }
    }
    
    void VerifyCodeData::remove(const std::string& cid) {
        try{
            auto rtx = _redis->transaction(false, false);
            auto redis = rtx.redis();
             // 组织缓存key
            std::string key = getCacheKey(cid);
            // 删除缓存数据
            redis.del(key);
        }catch (const vp_error::VPException& e) {
            ERR("删除缓存验证码失败: {}", cid, e.what());
            throw vp_error::VPException(vp_error::VpError::REDIS_OP_FAILED);
        }
    }

    VerifyCode::ptr VerifyCodeData::get(const std::string& cid) {
        VerifyCode::ptr code;
        try{
            auto rtx = _redis->transaction(false, false);
            auto redis = rtx.redis();
             // 组织缓存key
            std::string key = getCacheKey(cid);
            std::unordered_map<std::string, std::string> map;
            redis.hgetall(key, std::inserter(map, map.begin()));

            if(map.empty()) {
                return nullptr;
            }
            // 解析缓存数据
            code = std::make_shared<VerifyCode>();
            code->code_id = cid;
            code->session_id = map[_key_ssid];
            code->code = map[_key_code];
            code->email = map[_key_email];
            
        }catch (const vp_error::VPException& e) {
            ERR("从缓存获取验证码失败: {}", cid, e.what());
            throw vp_error::VPException(vp_error::VpError::REDIS_OP_FAILED);
        }
        return code;
    }

    std::string VerifyCodeData::getCacheKey(const std::string& cid) {
        return _prefix + cid;
    }


} // namespace ssy_videoplayer_data