#include <video_like.h>
#include <cache_sync.h>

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
    //     //新增视频点赞
    //     odb::transaction mtx(mysql->begin());
    //     ssy_videoplayer_data::VideoLikeData vld(mtx);
    //     vld.insert("video_6", "user_id_1");
    //     vld.insert("video_6", "user_id_2");
    //     vld.insert("video_6", "user_id_4");
    //     mtx.commit();
    // }
    // {
    //     odb::transaction mtx(mysql->begin());
    //     ssy_videoplayer_data::VideoLikeData vld(mtx);
    //     vld.cancel("video_6", "user_id_2");
    //     mtx.commit();
    // }
    // {
    //     odb::transaction mtx(mysql->begin());
    //     ssy_videoplayer_data::VideoLikeData vld(mtx);
    //     std::cout << vld.judge("video_6", "user_id_1") << std::endl;
    //     std::cout << vld.judge("video_6", "user_id_2") << std::endl;
    //     std::cout << vld.judge("video_6", "user_id_3") << std::endl;
    //     std::cout << vld.judge("video_6", "user_id_4") << std::endl;
    //     mtx.commit();
    // }
    {
        odb::transaction mtx(mysql->begin());
        ssy_videoplayer_data::VideoLikeData vld(mtx);
        vld.remove("video_6");
        mtx.commit();
    }
    return 0;
}