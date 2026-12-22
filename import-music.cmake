# 从本地视频提取立体声 PCM，供 Windows 资源编译器打包。
find_program(FFMPEG ffmpeg REQUIRED)
set(output "${CMAKE_CURRENT_LIST_DIR}/assets/music")
file(MAKE_DIRECTORY "${output}")

function(import_track name file gain)
    execute_process(
        COMMAND "${FFMPEG}" -v error -nostdin -y -i "${MUSIC_DIR}/${file}.mp4"
                -map 0:a:0 -vn -af "volume=${gain}dB" -ar 44100 -ac 2 -f s16le "${output}/${name}.pcm"
        COMMAND_ERROR_IS_FATAL ANY)
endfunction()

# 三首素材的平均音量分别为 -17.7、-13.4 和 -10.1 dB，给音效留出余量。
import_track(menu "泰拉瑞亚-海洋之夜-Ocean Night" -7)
import_track(campaign "泰拉瑞亚 来世-Otherworld boss1" -11.3)
import_track(versus "泰拉瑞亚 来世-Otherworld boss2" -14.6)
