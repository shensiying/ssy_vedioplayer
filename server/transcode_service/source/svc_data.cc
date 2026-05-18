#include "svc_data.h"

namespace svc_transcode {
    SvcData::SvcData(const std::shared_ptr<odb::database>& mysql)
        : _mysql(mysql) {}
        
    ssy_videoplayer_data::Video::ptr SvcData::getVideo(const std::string& vid) {
        ssy_videoplayer_data::Video::ptr video;
        try {
            odb::transaction mtx(_mysql->begin());
            ssy_videoplayer_data::VideoDBData vdd(mtx);
            video = vdd.get(vid);
            mtx.commit();
        } catch (const vp_error::VPException &e) {
            throw;
        } catch (const std::exception &e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
        return video;
    }
    
    ssy_videoplayer_data::File::ptr SvcData::getFile(const std::string& fid) {
        ssy_videoplayer_data::File::ptr file;
        try {
            odb::transaction mtx(_mysql->begin());
            ssy_videoplayer_data::FileData fd(mtx);
            file = fd.selectById(fid);
            mtx.commit();
            if (!file) {
                throw vp_error::VPException(vp_error::VpError::FILE_NOT_EXIST);
            }
        } catch (const vp_error::VPException &e) {
            throw;
        } catch (const std::exception &e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
        return file;
    }
    
    void SvcData::setVideo(ssy_videoplayer_data::Video::ptr& video) {
        try {
            odb::transaction mtx(_mysql->begin());
            ssy_videoplayer_data::VideoDBData vdd(mtx);
            vdd.set(video);
            mtx.commit();
        } catch (const vp_error::VPException &e) {
            throw;
        } catch (const std::exception &e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
    }
    
    void SvcData::setFile(ssy_videoplayer_data::File::ptr& file) {
        try {
            odb::transaction mtx(_mysql->begin());
            ssy_videoplayer_data::FileData fd(mtx);
            fd.update(*file);
            mtx.commit();
        } catch (const vp_error::VPException &e) {
            throw;
        } catch (const std::exception &e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
    }
    
    void SvcData::newFile(ssy_videoplayer_data::File& file) {
        try {
            odb::transaction mtx(_mysql->begin());
            ssy_videoplayer_data::FileData fd(mtx);
            fd.insert(file);
            mtx.commit();
        } catch (const vp_error::VPException &e) {
            throw;
        } catch (const std::exception &e) {
            throw vp_error::VPException(vp_error::VpError::SERVER_INERNAL_ERROR);
        }
    }
}