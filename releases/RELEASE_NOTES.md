## LumenOS 1.6.5 cho Metalio E-Ink 4 Plus (ESP32-S31)

- **OPDS an toàn hơn:** tên đăng nhập và mật khẩu chỉ gửi tới đúng máy chủ OPDS đã cài (hoặc chính máy chủ đó qua HTTPS). Không theo chuyển hướng từ HTTPS xuống HTTP. Sách có link chuyển hướng (CDN) nay tải được. Tải lại một cuốn đã có không làm mất bản cũ nếu tải lỗi.
- **Bớt lật hai trang một lúc:** chạm dội ngay sau khi nhấc tay không còn tính là chạm; ngay sau khi qua chương, lệnh lật cùng chiều trong 800 ms đầu bị bỏ qua.
- **Mục lục TXT đủ chương hơn:** nhận dòng tiêu đề chương dài tới 96 byte (trước là 40, tiêu đề dài bị bỏ qua).
- **Sửa ghi tệp trên thẻ:** cache bìa, hình nền và giấy phép phông ghi đè được tệp cũ; báo cáo lỗi 0 byte không còn bị ghi lại liên tục.

Bản này chỉ phát hành **Full 1.6.5**. Love Book giữ nguyên **1.5.18-love** và không còn được cập nhật.

Máy đang chạy LumenOS 1.5.1 trở lên cập nhật qua Wi-Fi (OTA) hoặc chọn Cập nhật ứng dụng trên Web Flash, giữ cài đặt và sách. Máy dùng kênh dpReader cũ hoặc LumenOS 1.5.0 cần chuyển kênh qua USB một lần.

Đã build và kiểm thử trên máy tính; chưa nạp/nghiệm thu trên thiết bị.

[Web Flash](https://loozzi.github.io/lumenos/) · [Changelog](https://github.com/loozzi/lumenos/blob/main/docs/CHANGELOG.md)
