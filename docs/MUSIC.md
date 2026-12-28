# Music trên Metalio E-Ink4 Plus

1. Tạo thư mục `Music` ở gốc thẻ microSD. Chép nhạc vào đó bằng đầu đọc thẻ hoặc chế độ USB đọc thẻ. Có thể chia album thành thư mục con.
2. Trên LumenOS Full, mở **Ứng dụng → Music**. Chạm tên thư mục để mở, hoặc chạm tên bài để phát. Dùng **Bài trước**, **Bài sau**, **Phát/Tạm dừng** và phím âm lượng cạnh máy để điều khiển.
3. Loa tích hợp là đầu ra mặc định. Để dùng tai nghe, rút cáp sạc hoặc máy tính, cắm tai nghe USB-C kỹ thuật số, rồi chọn **Tai nghe USB-C** ở góc phải và phát bài. Khi đang phát qua USB-C, rút tai nghe sẽ dừng bài.

Music đọc FLAC và WAV PCM mono/stereo từ 8 đến 192 kHz. WAV PCM hỗ trợ 8, 16, 24 và 32 bit. Music cũng phát MP3 mono/stereo. Loa tích hợp nhận tín hiệu mono 16 kHz qua mô-đun âm thanh của bo. Tai nghe hoặc adapter USB-C cần có DAC hỗ trợ **USB Audio Class 1.0** với PCM stereo 16 bit. Music thử tốc độ nguồn nếu không quá 48 kHz, rồi thử 48 kHz và 44,1 kHz. Tai nghe analog thụ động và thiết bị chỉ hỗ trợ UAC 2.0 không dùng được với ngõ này.

Chế độ USB-C dùng cổng để cấp điện cho DAC. Trong phiên phát USB-C, cổng dành cho tai nghe. Đóng Music, khóa máy hoặc tháo thẻ thì phiên phát kết thúc. Music hiển thị tối đa 256 mục hợp lệ mỗi thư mục. Nếu thư mục nhạc lớn hơn, chia thành các thư mục album nhỏ hơn.

## Kiểm thử

Chạy `python3 tools/music_decode_host_test.py` để kiểm tra mẫu FLAC 24 bit và WAV bằng giá trị PCM gốc, đọc MP3, chuyển mono sang hai kênh và từ chối tệp lỗi. Để nghiệm thu thiết bị, xác nhận loa phát được cả ba định dạng, thử DAC UAC 1.0, rút DAC trong khi phát và kiểm tra máy trở lại nhận USB truyền tệp hoặc sạc sau khi thoát Music.

Tham chiếu phần cứng và giao thức tại [CloudZao Metalio E-Ink4 Plus](https://github.com/CloudZao/Metalio-E-INK4-Plus/blob/main/README.md), [EchoPoint trên Metalio E-Ink 4 Plus](https://github.com/hva-org/echopoint#how-the-audio-gets-out) và [Espressif USB Host UAC](https://components.espressif.com/components/espressif/usb_host_uac/versions/1.5.1).
