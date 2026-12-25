find_program(FFMPEG ffmpeg REQUIRED)
set(output "${CMAKE_CURRENT_LIST_DIR}/assets/logo")
file(MAKE_DIRECTORY "${output}")
execute_process(COMMAND "${FFMPEG}" -v error -nostdin -y -i "${CMAKE_CURRENT_LIST_DIR}/xqc.png"
    -vf "scale=192:192:flags=lanczos,unsharp=5:5:0.9" -pix_fmt rgb24 -f rawvideo
    "${output}/portrait.rgb" COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${FFMPEG}" -v error -nostdin -y
    -i "${CMAKE_CURRENT_LIST_DIR}/valve logo动画 绝对高清-p01-64.mp4"
    -map 0:a:0 -vn -t 10.9 -af "volume=-4dB,afade=t=out:st=10.17:d=0.73" -ar 44100 -ac 2 -c:a pcm_s16le
    "${output}/opening.wav" COMMAND_ERROR_IS_FATAL ANY)
