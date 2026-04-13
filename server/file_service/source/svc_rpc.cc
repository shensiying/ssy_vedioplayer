#include <ssy_scaffold/util.h>
#include <ssy_scaffold/brpc.h>
#include "svc_rpc.h"
#include "../../common/error.h"
#include <ssy_scaffold/fastdfs.h>


namespace svc_file {

    const size_t FileServiceImpl::uuid_length = 16;
    
    FileServiceImpl::FileServiceImpl(const SvcData::ptr& svc_data)
        : _svc_data(svc_data) {}

    void FileServiceImpl::uploadPhoto(::google::protobuf::RpcController* controller,
                const ::api_message::UploadImageReq* request,
                ::api_message::UploadImageRsp* response,
                ::google::protobuf::Closure* done) {
        //当done_guard被释放的时候执行done->Run()来完成本次rpc调用
        brpc::ClosureGuard done_guard(done);

        // 1. 获取请求元素: 请求ID, 会话ID（用于获取用户ID）, 文件数据, 文件mime
        const std::string &rid = request->requestid();
        const std::string &session_id = request->sessionid();
        auto &file_info = request->fileinfo();
        const std::string &file_mime = file_info.filemime();
        const std::string &file_data = file_info.filedata();
       
        try {
            // 2. 通过会话ID查询会话信息, 获得上传者用户ID（缓存未命中则从数据库获取）
            auto p_uploader = _svc_data->getSessionUser(session_id);
            if (!p_uploader) {
                throw vp_error::VPException(vp_error::VpError::INVALID_SESSION);
            }
            // 3. 将文件数据上传到FDFS进行存储,并获取FDFS文件ID--作为存储路径PATH
            size_t file_size = file_data.size();
            auto file_path = ssy_fastdfs::FastdfsClient::upload_from_buff(file_data);
            if (!file_path) {
                throw vp_error::VPException(vp_error::VpError::UPLOAD_FILE_TO_FDFS_FAILED);
            }

            // 4. 生成文件ID, 向数据库新增文件信息（文件ID，文件大小，文件mime，上传用户ID，存储路径）
            std::string file_id = ssy_util::Random::code(uuid_length);
            
            ssy_videoplayer_data::File file;
            file.set_file_id(file_id);
            file.set_uploader_uid(*p_uploader);
            file.set_path(*file_path);
            file.set_size(file_size);
            file.set_mime(file_mime);
    
            bool ret = _svc_data->newFileMeta(file);
            if (!ret) {
                throw vp_error::VPException(vp_error::VpError::DATABASE_OP_FAILED);
            }

            // 5. 返回响应信息: 文件ID
            response->set_requestid(rid);
            response->set_errorcode((int)vp_error::VpError::SUCCESS);
            response->set_errormsg(vp_error::vp_error_to_string(vp_error::VpError::SUCCESS));
            auto* result = response->mutable_result();
            result->set_fileid(file_id);

        }catch (vp_error::VPException& e) {
            response->set_requestid(rid);
            response->set_errorcode((int)e.errCode());
            response->set_errormsg(e.what());
        }
    }

    void FileServiceImpl::downloadPhoto(::google::protobuf::RpcController* controller,
                const ::api_message::DownloadImageReq* request,
                ::api_message::DownloadImageRsp* response,
                ::google::protobuf::Closure* done) {
        //当done_guard被释放的时候执行done->Run()来完成本次rpc调用        
        brpc::ClosureGuard done_guard(done);
        // 1. 获取请求元素: 请求ID，文件ID
        const std::string& rid = request->requestid();
        const std::string& file_id = request->fileid();
        
        try {
            // 2. 从数据库通过文件ID查询文件信息（文件ID，文件大小，文件mime，上传用户ID，存储路径）
            auto file = _svc_data->getFileMeta(file_id);
            if (!file) {
                throw vp_error::VPException(vp_error::VpError::FILE_NOT_EXIST);
            }

            // 3. 通过文件信息中的路径,从FDFS进行文件数据下载到内存中
            std::string path = file->path();
            std::string file_data;
            bool ret = ssy_fastdfs::FastdfsClient::download_to_buff(path, file_data);
            if (!ret) {
                throw vp_error::VPException(vp_error::VpError::DOWNLOAD_FILE_FROM_FDFS_FAILED);
            }

            // 4. 返回响应信息: 文件ID, 上传者ID, mime, 文件大小, 文件内容
            response->set_requestid(rid);
            response->set_errorcode((int)vp_error::VpError::SUCCESS);
            response->set_errormsg(vp_error::vp_error_to_string(vp_error::VpError::SUCCESS));
            auto* result = response->mutable_result();
            result->set_fileid(file->file_id());
            result->set_filesize(file->size());
            result->set_uploader(file->uploader_uid());
            result->set_filemime(file->mime());
            result->set_filedata(file_data);

        }catch (vp_error::VPException& e) {
            response->set_requestid(rid);
            response->set_errorcode((int)e.errCode());
            response->set_errormsg(e.what());
        }
    }

    void FileServiceImpl::uploadVideo(::google::protobuf::RpcController* controller,
                const ::api_message::UploadVideoReq* request,
                ::api_message::UploadVideoRsp* response,
                ::google::protobuf::Closure* done) {
        //当done_guard被释放的时候执行done->Run()来完成本次rpc调用        
        brpc::ClosureGuard done_guard(done);
        // 1. 获取请求元素: 请求ID, 会话ID（用于获取用户ID）, 文件数据, 文件mime
        const std::string &rid = request->requestid();
        const std::string &session_id = request->sessionid();
        auto& file_info = request->fileinfo();
        const std::string& file_mime = file_info.filemime();
        const std::string& file_data = file_info.filedata();
        
        try {
            // 2. 通过会话ID查询会话信息, 获得上传者用户ID（缓存未命中则从数据库获取）
            auto p_uploader = _svc_data->getSessionUser(session_id);
            if (!p_uploader) {
                throw vp_error::VPException(vp_error::VpError::INVALID_SESSION);
            }
            // 3. 将文件数据上传到FDFS进行存储,并获取FDFS文件ID--作为存储路径PATH
            size_t file_size = file_data.size();
            auto file_path = ssy_fastdfs::FastdfsClient::upload_from_buff(file_data);
            if (!file_path) {
                throw vp_error::VPException(vp_error::VpError::UPLOAD_FILE_TO_FDFS_FAILED);
            }
            
            // 4. 生成文件ID, 向数据库新增文件信息（文件ID，文件大小，文件mime，上传用户ID，存储路径）
            std::string file_id = ssy_util::Random::code(uuid_length);
            ssy_videoplayer_data::File file;
            file.set_file_id(file_id);
            file.set_uploader_uid(*p_uploader);
            file.set_path(*file_path);
            file.set_size(file_size);
            file.set_mime(file_mime);
            bool ret = _svc_data->newFileMeta(file);
            if (!ret) {
                throw vp_error::VPException(vp_error::VpError::DATABASE_OP_FAILED);
            }
            // 5. 返回响应信息: 文件ID
            response->set_requestid(rid);
            response->set_errorcode((int)vp_error::VpError::SUCCESS);
            response->set_errormsg(vp_error::vp_error_to_string(vp_error::VpError::SUCCESS));
            auto* result = response->mutable_result();
            result->set_fileid(file_id);

        }catch (vp_error::VPException& e) {
            response->set_requestid(rid);
            response->set_errorcode((int)e.errCode());
            response->set_errormsg(e.what());
        }
    }

    void FileServiceImpl::downloadVideo(::google::protobuf::RpcController* controller,
                const ::api_message::DownloadVideoReq* request,
                ::api_message::DownloadVideoRsp* response,
                ::google::protobuf::Closure* done) {
        //当done_guard被释放的时候执行done->Run()来完成本次rpc调用        
        brpc::ClosureGuard done_guard(done);
        // 1. 获取请求元素: 请求ID，文件ID
        const std::string& rid = request->requestid();
        const std::string& file_id = request->fileid();

        try {
            // 2. 从数据库通过文件ID查询文件信息（文件ID，文件大小，文件mime，上传用户ID，存储路径）
            auto file = _svc_data->getFileMeta(file_id);
            if (!file) {
                throw vp_error::VPException(vp_error::VpError::FILE_NOT_EXIST);
            }

            // 3. 通过文件信息中的路径,从FDFS进行文件数据下载到内存中
            std::string path = file->path();
            std::string file_data;
            bool ret = ssy_fastdfs::FastdfsClient::download_to_buff(path, file_data);   
            if (!ret) {
                throw vp_error::VPException(vp_error::VpError::DOWNLOAD_FILE_FROM_FDFS_FAILED);
            }
            
            // 4. 返回响应信息: 文件ID, 上传者ID, mime, 文件大小, 文件内容
            response->set_requestid(rid);
            response->set_errorcode((int)vp_error::VpError::SUCCESS);
            response->set_errormsg(vp_error::vp_error_to_string(vp_error::VpError::SUCCESS));
            auto* result = response->mutable_result();
            result->set_fileid(file->file_id());
            result->set_filesize(file->size());
            result->set_uploader(file->uploader_uid());
            result->set_filemime(file->mime());
            result->set_filedata(file_data);

        }catch (vp_error::VPException& e) {
            response->set_requestid(rid);
            response->set_errorcode((int)e.errCode());
            response->set_errormsg(e.what());
        }
    }
}