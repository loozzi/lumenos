# Music trên Metalio E-Ink4 Plus

1. Tạo thư mục `Music` ở gốc thẻ microSD. Chép nhạc vào đó bằng đầu đọc thẻ hoặc chế độ USB đọc thẻ. Có thể chia album thành thư mục con.
2. Trên LumenOS Full, mở **Ứng dụng → Music**. Chạm tên thư mục để mở, hoặc chạm tên bài để phát. Dùng **Bài trước**, **Bài sau**, **Phát/Tạm dừng** và phím âm lượng cạnh máy để điều khiển.
3. Loa tích hợp là đầu ra mặc định. Để dùng tai nghe, rút cáp sạc hoặc máy tính, cắm tai nghe USB-C kỹ thuật số, rồi chạm **Đầu ra** ở góc phải tới khi hiện **USB-C** và phát bài. Khi đang phát qua USB-C, rút tai nghe sẽ dừng bài.

Music đọc FLAC và WAV PCM mono/stereo từ 8 đến 192 kHz. WAV PCM hỗ trợ 8, 16, 24 và 32 bit. Music cũng phát MP3 mono/stereo. Loa tích hợp nhận tín hiệu mono 16 kHz qua mô-đun âm thanh của bo. Từ bản thử 1.8.3, Music nhận DAC với **USB Audio Class 1.0 hoặc 2.0** và PCM stereo 16–32 bit. Music thử tốc độ nguồn nếu không quá 48 kHz, sau đó thử 48 kHz và 44,1 kHz. Đầu ra này cần tai nghe USB-C kỹ thuật số hoặc adapter có DAC.

Chế độ USB-C dùng cổng để cấp điện cho DAC. Trong phiên phát USB-C, cổng dành cho tai nghe. Đóng Music, khóa máy hoặc tháo thẻ thì phiên phát kết thúc. Music hiển thị tối đa 256 mục hợp lệ mỗi thư mục. Nếu thư mục nhạc lớn hơn, chia thành các thư mục album nhỏ hơn.

## Kiểm thử

Chạy `python3 tools/music_decode_host_test.py` để kiểm tra mẫu FLAC 24 bit và WAV bằng giá trị PCM gốc, đọc MP3, chuyển mono sang hai kênh và từ chối tệp lỗi. Để nghiệm thu thiết bị, xác nhận loa phát được cả ba định dạng, thử DAC UAC 1.0 và 2.0, rút DAC trong khi phát và kiểm tra máy trở lại nhận USB truyền tệp hoặc sạc sau khi thoát Music.

Tham chiếu phần cứng và giao thức tại [CloudZao Metalio E-Ink4 Plus](https://github.com/CloudZao/Metalio-E-INK4-Plus/blob/main/README.md), [EchoPoint trên Metalio E-Ink 4 Plus](https://github.com/hva-org/echopoint#how-the-audio-gets-out) và [USB Host UAC 2.0 cho ESP32-S31](https://components.espressif.com/components/fenfutao/usb_host_uac2/versions/1.0.1).
