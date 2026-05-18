#pragma once 
#include <video.h>
#include <file.h>

namespace svc_transcode {

    class SvcData {
        public:
            using ptr = std::shared_ptr<SvcData>;

            SvcData(const std::shared_ptr<odb::database>& mysql);
            ssy_videoplayer_data::Video::ptr getVideo(const std::string& vid);
            ssy_videoplayer_data::File::ptr getFile(const std::string& fid);
            void setVideo(ssy_videoplayer_data::Video::ptr& video);
            void setFile(ssy_videoplayer_data::File::ptr& file);
            void newFile(ssy_videoplayer_data::File& file);

        private:
            std::shared_ptr<odb::database> _mysql;
    };
}