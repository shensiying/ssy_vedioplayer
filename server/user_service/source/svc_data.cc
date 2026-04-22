#include "svc_data.h"


namespace svc_user{


    SvcData::SvcData(const ssy_odb::mysql_settings& ms, const ssy_redis::redis_settings& rs, const ssy_mq::MQClient::ptr& mq) {
        _mysql = ssy_odb::DBFactory::mysql(ms);
        _redis = ssy_redis::RedisFactory::create(rs);
        _cache_sync = ssy_videoplayer_data::RemoveCacheFactory::create(mq, _redis);
    }

    //临时用户登录数据处理: 生成会话ID,向数据库新增临时会话信息
    std::string SvcData::tempLogin() {
        std::string ssid = ssy_util::Random::code();
        ssy_videoplayer_data::Session ss(ssid);
        try {
            odb::transaction mtx(_mysql->begin());
            auto rtx = _redis->transaction(false, false);

            ssy_videoplayer_data::SessionData sd(mtx, rtx, _cache_sync);
            sd.insert(ss);

            mtx.commit();
        }catch (const vp_error::VPException& e) {
            throw;
        }catch (const std::exception& e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
        return ssid;
    }

    //会话用户登录: 获取会话信息, 返回会话是否是临时会话
    bool SvcData::sessionLogin(const std::string& ssid) {
        try {
            odb::transaction mtx(_mysql->begin());
            auto rtx = _redis->transaction(false, false);

            ssy_videoplayer_data::SessionData sd(mtx, rtx, _cache_sync);
            auto session = sd.selectBySid(ssid);
            if(session == nullptr) {
                ERR("未找到会话信息: {}", ssid);
                throw vp_error::VPException(vp_error::VpError::SESSION_INVALID);
            }
            mtx.commit();
            if(session->user_id()) {
                return false;
            }
            return true;
        }catch (const vp_error::VPException& e) {
            throw;
        }catch (const std::exception& e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
    }

    //获取验证码: 生成验证码和验证码ID,添加验证码信息缓存; 返回验证码ID
    void SvcData::getVCode(const std::string& ssid, std::string& cid, std::string& code, const std::string& email) {
        cid = ssy_util::Random::code();
        code = ssy_util::Random::code(_code_length);
        try {

            ssy_videoplayer_data::VerifyCodeData vcd(_redis);
            vcd.insert(ssid, cid, code, email);
            
        }catch (const vp_error::VPException& e) {
            throw;
        }catch (const std::exception& e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
    }
    
    //注册或登录: 获取验证码信息进行比对;  判断email是否已注册; 未注册-新增用户,新增身份信息,更新会话信息; 已注册-更新会话信息
    void SvcData::regOrLogin(const std::string& ssid, const std::string& cid, const std::string& code, const std::string& email) {
        try {
            odb::transaction mtx(_mysql->begin());
            auto rtx = _redis->transaction(false, false);
            //1. 通过验证码ID获取验证码信息,进行验证码的一致性比对,若错误则抛出异常
            ssy_videoplayer_data::VerifyCodeData vcd(_redis);
            auto vc = vcd.get(cid);
            if (!vc || vc->session_id != ssid || vc->code_id != cid || vc->code != code) {
                ERR("验证信息错误: {}-{}-{}", cid, ssid, code);
                throw vp_error::VPException(vp_error::VpError::VERIFY_CODE_ERROR);
            }

            //2. 判断邮箱是否已注册(未注册则注册+登录 / 已注册则登录)
            ssy_videoplayer_data::UserData ud(mtx, _redis, _cache_sync);
            bool ret = ud.isExist(email);
            if(ret == false) {
                // 未注册处理: 新增用户信息; 新增用户身份角色;  更新会话信息(有用户ID的会话信息)
                // 1. 新增用户信息
                std::string uid = ssy_util::Random::code();
                ud.insert(uid, email);

                // 2. 新增用户身份角色
                ssy_videoplayer_data::UserIdentifyRoleData uird(mtx, rtx, _cache_sync);
                uird.insert(uid, ssy_videoplayer_data::IdentifyType::NORMAL, ssy_videoplayer_data::RoleType::USER_NORNAL);
                
                // 3. 更新会话信息(有用户ID的会话信息)
                ssy_videoplayer_data::SessionData sd(mtx, rtx, _cache_sync);
                ssy_videoplayer_data::Session ss(ssid, uid);
                sd.update(ss);
            }
            else {
                // 已注册处理: 获取会话信息; 若会话已登录则报错; 通过邮箱获取用户信息; 删除用户的所有会话; 更新会话信息(有用户ID的会话信息)
                // 1. 获取会话信息
                ssy_videoplayer_data::SessionData sd(mtx, rtx, _cache_sync);
                auto ss = sd.selectBySid(ssid);
                if(ss == nullptr) {
                    ERR("未找到会话信息: {}", ssid);
                    throw vp_error::VPException(vp_error::VpError::SESSION_INVALID);
                }

                // 2. 若会话已登录则报错
                auto uid = ss->user_id();
                if(uid) {
                    // 能进行注册/登录,必然当前会话是一个临时会话,这个会话中不应该有会话ID
                    ERR("当前客户端会话已登录: {}-{}", ssid, *uid);
                    throw vp_error::VPException(vp_error::VpError::SESSION_ALREADY_LOGIN);
                }

                // 3. 通过邮箱获取用户信息
                auto user = ud.getUserByEmail(email);
                if(user == nullptr) {
                    ERR("没有通过邮箱找到用户信息: {}", email);
                    throw vp_error::VPException(vp_error::VpError::EMAIL_USER_NOT_EXISTS);
                }

                // 4. 删除用户的所有会话 更新会话信息(有用户ID的会话信息)
                sd.removeBySid(ssid);         //删除用户历史会话(不支持多地登录)
                ss->set_user_id(user->user_id());
                sd.update(*ss);
            }
            mtx.commit();
        }catch (const vp_error::VPException &e) {
            throw;
        }catch (const std::exception &e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
    }
    
    //用户名登录: 通过用户名获取用户信息; 进行密码比对; 更新会话信息
    void SvcData::normalLogin(const std::string& ssid, const std::string& username, const std::string& passwd) {
        try {
            odb::transaction mtx(_mysql->begin());
            auto rtx = _redis->transaction(false, false);

            // 1. 通过用户名获取用户信息 并进行 密码比对
            ssy_videoplayer_data::UserData ud(mtx, rtx, _cache_sync);
            auto user = ud.verify(username, passwd);
            if (!user) {
                INF("用户名密码验证失败: {}-{}", username, passwd);
                throw vp_error::VPException(vp_error::VpError::USERNAME_OR_PASSWD_ERROR);
            }

            // 2. 更新会话信息(有用户ID的会话信息)
            ssy_videoplayer_data::SessionData sd(mtx, rtx, _cache_sync);
            sd.removeByUid(user->user_id());
            ssy_videoplayer_data::Session ss(ssid, user->user_id());
            sd.update(ss);

            mtx.commit();
        }catch (const vp_error::VPException &e) {
            throw;
        }catch (const std::exception &e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
    }
    
    //退出登录: 获取会话信息; 更新会话信息
    std::string SvcData::logout(const std::string& ssid);

    //修改昵称: 获取会话信息, 更新昵称
    void SvcData::setNickname(const std::string& ssid, const std::string& name);

    //修改密码: 获取会话信息, 更新密码
    void SvcData::setPassword(const std::string& ssid, const std::string& passwd);

    //修改头像: 获取会话信息, 更新头像
    std::optional<std::string> SvcData::setAvatar(const std::string& ssid, const std::string& avatar);

    //修改状态: 获取会话信息; 获取会话用户身份角色判断是否管理员,以及是否启用; 获取目标用户身份角色; 修改用户状态
    void SvcData::setStatus(const std::string& ssid, const std::string& uid, ssy_videoplayer_data::UserStatus status);

    //获取用户详细信息: 获取会话信息; 获取目标用户基础用户信息,获取目标用户身份角色;获取目标用户统计数据;判断会话用户是否关注了目标用户
    ssy_videoplayer_data::DetailUser::ptr SvcData::getUser(const std::string& ssid, const std::optional<std::string>& uid = std::optional<std::string>());
    
    //新增关注: 获取会话信息; 新增关注关系(判断是否已关注,判断目标是否是自己)
    void SvcData::newFollow(const std::string& ssid, const std::string& uid);
    //取消关注: 获取会话信息; 删除关注关系
    void SvcData::delFollow(const std::string& ssid, const std::string& uid);
    //新增管理员: 获取会话信息,获取会话用户身份角色(判断是否是管理员,是否启用, 目标与自己的管理等级); 新增管理员信息/更新普通用户信息,添加身份信息
    void SvcData::newAdmin(const std::string& ssid, const api_message::AdminInfo& info);

    //编辑管理员: 获取会话信息,获取会话用户身份角色(判断是否是管理员,是否启用, 目标与自己的管理等级); 更新管理员信息
    // 如果更新的是自己的信息,则不能修改自己的状态
    void SvcData::setAdmin(const std::string& ssid, const api_message::AdminInfo& info);

    //删除管理员: 获取会话信息,获取会话用户身份角色(判断是否是管理员,是否启用, 目标与自己的管理等级); 删除用户身份角色
    void SvcData::delAdmin(const std::string& ssid, const std::string& uid);
    
    //获取管理员列表: 获取会话信息(判断是否是管理员,是否启用, 目标与自己的管理等级); 获取管理员列表
    ssy_videoplayer_data::StatusIdentifyUserList::ptr SvcData::getAdminList(const std::string& ssid, ssy_videoplayer_data::UserStatus status, size_t page, size_t count);
    
    //通过邮箱获取管理员: 获取会话信息(判断是否是管理员,是否启用, 目标与自己的管理等级); 获取管理员信息
    ssy_videoplayer_data::StatusIdentifyUser::ptr SvcData::getAdmin(const std::string& ssid, const std::string& email);


}