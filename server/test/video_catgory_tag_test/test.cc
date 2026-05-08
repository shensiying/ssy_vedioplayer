#include <video_catgory_tag.h>


int main()
{
    ssy_log::logInit();
    ssy_odb::mysql_settings msettings = {
        .host = "169.254.128.1",
        .passwd = "123456",
        .db = "vptest",
        .connection_pool_size = 5
    };

    auto mysql = ssy_odb::DBFactory::mysql(msettings);
    // {
    //     //新增视频分类标签
    //     odb::transaction mtx(mysql->begin());
    //     ssy_videoplayer_data::VideoCatgoryTagData vct(mtx);
    //     vct.insert("video_1", 1, 1);
    //     vct.insert("video_1", 1, 2);
    //     vct.insert("video_1", 1, 3);
    //     vct.insert("video_2", 1, 1);
    //     vct.insert("video_2", 1, 2);
    //     vct.insert("video_3", 1, 3);
    //     mtx.commit();
    // }
    {
        // 获取视频分类标签信息
        odb::transaction mtx(mysql->begin());
        ssy_videoplayer_data::VideoCatgoryTagData vct(mtx);
        unsigned int cid = 0;
        std::vector<unsigned int> tags;
        vct.getCatgoryTags("video_1", cid, tags);
        std::cout << "catgory: " << cid << std::endl;
        for(auto &tag : tags) {
            std::cout << "tag: " << tag << std::endl;
        }
        mtx.commit();
    }
    {
        // 删除视频分类标签
        odb::transaction mtx(mysql->begin());
        ssy_videoplayer_data::VideoCatgoryTagData vct(mtx);
        vct.remove("video_2");
        mtx.commit();
    }
    return 0;
}