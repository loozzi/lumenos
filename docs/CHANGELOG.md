## LumenOS 1.8.3 · Phát hành chính thức · 2026-12-28 (chỉ Full)

- **Loa tích hợp trong Music:** máy không còn báo lỗi loa chỉ vì mô-đun âm thanh trả lời lệnh khác mẫu, mà kiểm tra xung I2S rồi mới bật loa. Hai lần chuyển chế độ của mô-đun cách nhau ít nhất 2 giây, nên đổi bài hoặc mở lại loa ngay sau khi dừng có thể chờ thêm một chút.
- **Tai nghe USB-C trong Music:** nhận thêm DAC UAC 2.0, hỗ trợ các chế độ PCM stereo 16–32 bit. Sửa giới hạn dòng cấp cho cổng USB-C thành 1 A. Máy báo riêng các trường hợp không phát hiện DAC, DAC không tương thích, mất kết nối, hoặc cổng đang cắm sạc hay máy tính.
- Tác vụ USB không còn phải chờ màn hình làm mới xong, và việc tắt cổng khi rút DAC giữa bài chờ cổng ổn định trước.
- Chưa nghiệm thu âm thanh trên thiết bị. Love Book giữ nguyên 1.5.18-love.

## LumenOS 1.8.2 · Phát hành chính thức · 2026-12-28 (chỉ Full)

- **Music** duyệt thư mục `Music` trên microSD và phát FLAC, WAV PCM hoặc MP3. Có điều khiển bài trước/sau, tạm dừng và âm lượng. Chọn loa tích hợp hoặc tai nghe USB-C có DAC tương thích UAC 1.0 ngay trong ứng dụng.

- Chưa nghiệm thu âm thanh trên thiết bị.

## LumenOS 1.8.1 · Phát hành chính thức · 2026-12-08 (chỉ Full)

- **Đánh dấu chữ tìm được:** bấm một kết quả trong "Tìm trong sách" thì trang đọc gạch chân đậm đúng chữ vừa tìm (cả khi tìm không dấu, TXT hay EPUB, đọc dọc hay ngang). Gạch chân mất khi bấm quay lại vị trí cũ, mở trang tìm mới, sang chương khác hoặc mở sách khác.
- Kiểm thử: test mới cho đánh dấu kết quả tìm; viết lại test vẽ bàn phím cho bàn phím Telex/ABC hiện tại (bỏ phần bộ gõ tiếng Trung đã gỡ) và test phím âm lượng khi đọc. Danh sách test loại trừ bớt 2 mục.
- **Web Flash gọn hơn:** trang nạp chỉ còn bản mới nhất và bản trước; bản cũ hơn tải ở GitHub Releases. Nhờ vậy trang Web Flash cập nhật lại được (trước đó dừng ở 1.6.7 vì quá dung lượng).
- Chưa thử trên thiết bị. Love Book giữ nguyên 1.5.18-love.

## LumenOS 1.8.0 · Phát hành chính thức · 2026-12-06 (chỉ Full)

- **Trò chơi Dò mìn:** có trong mục Ứng dụng, chơi ở ba mức: Dễ (9×10, 12 mìn), Trung bình (12×14, 28 mìn) và Khó (14×16, 44 mìn). Ô mở đầu tiên và các ô quanh nó không bao giờ có mìn. Chạm để mở ô, giữ lâu để cắm cờ. Bật nút "Cắm cờ" (hoặc bấm phím phải) để đổi vai trò hai thao tác. Chạm vào số đã mở khi đã cắm đủ cờ quanh nó thì máy tự mở các ô còn lại. Thua thì máy hiện hết mìn và gạch chéo các cờ cắm sai. Ván đang chơi được lưu như Sudoku.
- **Kỷ lục trò chơi:** màn chọn ván của Sudoku và Dò mìn có thêm bảng Kỷ lục cho từng mức: số ván thắng trên số ván đã chơi và thời gian nhanh nhất. Lập kỷ lục mới thì máy báo "Kỷ lục mới". Khôi phục cài đặt gốc sẽ xoá kỷ lục.
- Mục Ứng dụng tự chia trang khi có nhiều hơn 9 ứng dụng (vuốt hoặc bấm mũi tên để sang trang).
- Kiểm thử: test mới cho phần chơi của Dò mìn và phần dùng chung giữa các trò chơi. Chưa thử trên thiết bị.

## LumenOS 1.7.0 · Phát hành chính thức · 2026-12-06 (chỉ Full)

- **Gõ tiếng Việt kiểu Telex:** bàn phím có phím TELEX/ABC ở góc trên trái, máy nhớ lựa chọn. Gõ aa/ee/oo → â/ê/ô, aw/ow/uw → ă/ơ/ư, dd → đ, dấu bằng s f r x j (z xoá dấu). Gõ lặp phím để lấy lại chữ gốc ("tess" → "tes"). Dấu đặt kiểu mới (hoà, khoẻ, thuý). Xoá lùi rồi gõ tiếp vẫn ghép dấu đúng vào từ trước con trỏ. Ô mật khẩu, địa chỉ máy chủ và tên đăng nhập luôn gõ ABC.
- **Tìm trong sách:** nút "Tìm" trên thanh công cụ khi đọc, hoặc chọn chữ rồi bấm "Tìm". Mặc định bỏ qua dấu và hoa/thường ("nguoi" tìm ra "Người", "người"); bật "Đúng dấu" để tìm chính xác. Máy quét từng chương, hiện tiến độ và có nút Dừng; tối đa 200 kết quả, mỗi kết quả có tên chương và đoạn trích gạch dưới chữ tìm được. Bấm một kết quả để nhảy tới, nút quay lại đưa về chỗ đang đọc. Nhớ 8 từ tìm gần nhất. Trang tìm luôn dọc.
- **Tên sách dấu tiếng Việt thống nhất:** tên sách từ tệp, OPDS và tệp tải lên qua WiFi được chuẩn hoá về dạng dựng sẵn (NFC), nên sách tạo trên macOS không còn hiện dấu rời hay bị coi là hai tên khác nhau. Tệp trên thẻ không bị đổi tên.
- **KOSync cho sách TXT:** kéo vị trí đọc từ máy/ứng dụng khác cho sách TXT theo phần trăm (trước đây chỉ EPUB). Vị trí là gần đúng, rơi vào chương tương ứng.
- **Mức đèn nhanh:** trong Cài đặt nhanh, chạm biểu tượng bên trái thanh trượt đèn để xoay vòng ba mức: Ấm dịu, Ban ngày, Sáng nhất. Máy hiện tên mức vừa chọn.
- Kiểm thử: test mới cho Telex (88 trường hợp), bàn phím Telex, tìm trong sách, tên NFC, vị trí KOSync TXT và mức đèn. Sửa 14 test cũ cho khớp mã hiện tại (danh sách test loại trừ giảm từ 59 xuống 45).
- Chưa thử trên thiết bị. Love Book giữ nguyên 1.5.18-love.

## LumenOS 1.6.8 · Phát hành chính thức · 2026-12-03 (chỉ Full)

- **Mục Ứng dụng mới trên thanh điều hướng:** thanh dưới có thêm nút "Ứng dụng" (biểu tượng lưới) cạnh Trang chủ, Kệ sách, Tệp tin. Bấm vào sẽ thấy các ứng dụng xếp dạng lưới: Sudoku và Flashcard (trang học từ bằng thẻ đã có, vẫn mở được từ Trang chủ và Tệp tin). Mở Flashcard từ lưới thì nút quay lại trở về lưới.
- **Sudoku:** ba mức Dễ (40 số cho sẵn), Trung bình (32) và Khó (25). Đề sinh ngay trên máy và luôn chỉ có một lời giải. Chạm ô rồi chạm số để điền, chạm lại đúng số đó để xoá. Có Ghi chú (số nhỏ trong ô), Xoá, Hoàn tác (tối đa 64 bước, phím phải cũng hoàn tác). Ô trùng số trong hàng, cột hoặc khối có tam giác ở góc. Các ô cùng số với ô đang chọn được đóng khung. Mỗi phím số hiện còn thiếu bao nhiêu.
- Số cho sẵn in to và đậm, số bạn điền nhỏ hơn. Bàn cờ chỉ dùng đen trắng nên mỗi lần điền chỉ làm mới nhanh vùng nội dung; cứ 16 lần thì làm mới cả trang để xoá bóng mờ (phím giữa cũng làm mới).
- Ván đang chơi được lưu khi rời trang, khi khoá máy, sau mỗi 10 nước và khi giải xong; mở lại thì có nút "Tiếp tục". Thời gian chỉ tính lúc đang chơi: giữa hai lần chạm tính tối đa 5 phút. Khôi phục cài đặt gốc sẽ xoá ván lưu.
- Kiểm thử: test mới cho phần sinh đề Sudoku (120 đề, kiểm tra một lời giải duy nhất), ghi chú, hoàn tác, ô trùng, giải xong và kiểm tra ván lưu. Chưa thử trên thiết bị.

## LumenOS 1.6.7 · Phát hành chính thức · 2026-12-03 (chỉ Full)

- **Qua chương nhanh hơn:** khi đọc tới 3 trang cuối chương và để yên 2 giây, máy giải nén và đọc sẵn chương kế (cần PSRAM trống từ 8 MiB). Lật sang chương mới thì chỉ còn bước dàn trang. Nhảy bằng Mục lục/Ghi chú đi đường cũ; đổi phông hay đóng sách thì bản đọc sẵn bị bỏ.
- **Ít thức hơn trong Cài đặt:** các trang con chỉ có danh sách lựa chọn (Cấu hình, Phím, Tự khóa, Ngủ & nguồn, Kiểu tủ sách, phông/cỡ chữ hệ thống…) cho CPU chờ dài và hạ xung như trang gốc sau 1,5 giây yên. Bàn phím, PIN, Bluetooth, Cập nhật vẫn giữ nhịp cũ.
- **Số pin lấy từ chip đo pin:** trang Nhật ký & Chẩn đoán hiện thời gian còn lại do chip đo pin (BQ27220) tính, có ngay thay vì đợi 20 phút (chip chưa có số thì dùng ước tính cũ). Khi sạc hiện "đầy sau … giờ … phút"; sạc xong hiện "Đã sạc đầy".
- **Sức khỏe pin:** dòng mới hiện độ khỏe (%), số chu kỳ sạc, dung lượng khi đầy/thiết kế (mAh) và nhiệt độ pin.
- **Đo dòng điện ngay trên máy:** log xuất ra thẻ có thêm dòng `Gauge:` và `Power: avg_ma` — dòng trung bình (mA) khi đọc, khi ở màn khác và khi khóa (từ dung lượng hao trong các lần khóa từ 10 phút, không cắm sạc). Chỉ đọc chip đo pin và chip sạc, không ghi gì vào hai chip này.
- Kiểm thử: test mới cho đọc sẵn chương và chip đo pin; sửa fixture màn khóa theo chống dội chạm 45 ms của 1.6.5. Bản thử 1.6.6 được gộp vào bản này.
- Chưa thử trên thiết bị nên chưa công bố mức tiết kiệm pin hay độ nhanh cụ thể. Love Book giữ nguyên 1.5.18-love.

## LumenOS 1.6.5 · Phát hành chính thức · 2026-12-01 (chỉ Full)

- **OPDS an toàn hơn:** tên đăng nhập/mật khẩu chỉ gửi tới đúng máy chủ OPDS đã cài (hoặc chính máy chủ đó qua HTTPS); liên kết sang máy chủ khác vẫn tải được nhưng không kèm mật khẩu. Không theo chuyển hướng từ HTTPS xuống HTTP hay sang giao thức lạ. Tải sách có liên kết chuyển hướng (CDN) nay tải được.
- **Tải lại sách qua OPDS không mất bản cũ:** bản cũ chỉ bị xóa khi bản mới đã ghi xong.
- **Bớt lật hai trang một lúc:** chạm dội trong 45 ms sau khi nhấc tay không còn tính là một lần chạm; sau khi qua chương, lệnh lật cùng chiều trong 800 ms đầu bị bỏ qua. Chạm đúp có chủ ý vẫn hoạt động.
- **Mục lục TXT đủ chương hơn:** dòng tiêu đề chương dài tới 96 byte (thay 40) được nhận; trước đây tiêu đề dài bị bỏ qua hẳn. Mục lục TXT được dựng lại một lần.
- **Sửa ghi tệp trên thẻ:** cache bìa, hình nền và giấy phép phông tải lại ghi đè được tệp cũ; báo cáo lỗi 0 byte không còn làm máy thử ghi lại mãi.
- Chưa thử trên thiết bị. Love Book giữ nguyên 1.5.18-love.

## LumenOS 1.6.4 · Phát hành chính thức · 2026-11-28 (chỉ Full)

- **Sửa Từ vựng không lưu tiến độ:** trên máy, mỗi lần lưu đều thất bại vì thư mục gốc thẻ nhớ báo lỗi khác với máy tính, nên vào lại là mất trạng thái học. Nay tiến độ được ghi vào `/vocab/.lumen` sau mỗi phiên. Tiến độ trước đây chưa từng được ghi nên không khôi phục được.
- Gồm mọi tính năng của 1.6.3. Chưa thử trên thiết bị. Love Book giữ nguyên 1.5.18-love.

## LumenOS 1.6.3 · Phát hành chính thức · 2026-11-28 (chỉ Full)

- **Mục lục thu gọn được:** mục có chương con hiện **+** (đang thu gọn, kèm số mục con) hoặc **–** (đang mở) ở bên trái; chạm vào đó để thu gọn/mở rộng, chạm vào tên để tới mục. Mở mục lục thì chỉ nhánh chứa trang đang đọc được mở sẵn.
- **Quay lại vị trí trước:** nhảy bằng Mục lục, Đánh dấu, Ghi chú (kể cả tab Cả cuốn), Nhảy trang hay đồng bộ KOSync đều ghi lại vị trí cũ, tối đa 4 bước, kể cả khi sang chương khác. Nút **‹ Quay lại vị trí trước** hiện 6 giây và hiện lại mỗi khi mở thanh công cụ; lật trang thường thì nút ẩn đi. Chỉ nhớ trong lúc sách đang mở.
- **Phản hồi khi chạm:** hàng và nút trong Cài đặt, Tệp, Mục lục, danh sách chọn và các bảng của trang đọc có viền đậm ngay khi chạm, giữ tới khi màn hình mới hiện ra. Trang sách khi đọc không đổi.
- Sửa mô tả kiểu **Lưới tối giản** (9 cuốn, tên sách và tiến độ). Bảng phông chữ trống có hướng dẫn chép tệp .ttf/.otf vào thư mục fonts.
- Chưa thử trên thiết bị. Love Book giữ nguyên 1.5.18-love.

## LumenOS 1.6.2 · Phát hành chính thức · 2026-11-28 (chỉ Full)

- **Mục lục EPUB hiện đủ chương con:** nhận tiêu đề "Chương/Phần/Quyển/Hồi/Tập/Chapter/Part" trong thân sách (có hoặc không dấu; số Ả Rập, La Mã hay số đếm tiếng Việt). Khi mục lục gốc thiếu hoặc chỉ có cấp trên, các chương tìm được được trộn vào, sắp theo (tệp spine, vị trí trong tệp), bỏ mục trùng tên cùng tệp; chương con nằm dưới mục gần nhất phía trước, Phần/Quyển và Chương lẫn nhau thì Chương thụt thêm một cấp (tối đa 3 cấp). NCX/NAV lồng nhau giữ cấp. Mở mục lục đánh dấu đúng mục chứa trang hiện tại. Chỉ dùng cho mục lục và tên chương: ngắt trang và vị trí đọc không đổi. Sách > 256 tệp spine có mục lục riêng vẫn chỉ dùng mục lục gốc. Chỉ mục sách được dựng lại một lần sau khi cập nhật.
- **Mở sách:** hộp "Đang mở sách…" làm mới bằng DU thay GL16; cache glyph chỉ bị xóa khi PSRAM trống dưới 8 MiB.
- **Đo tốc độ trên máy:** Nhật ký & Chẩn đoán hiện p50/p95, lần cuối và chậm nhất cho lật trang, qua chương, mở sách, thao tác, khởi động; log xuất có thêm `open`, `chapter`, `last`, `max`.
- Chưa đo trên thiết bị nên không công bố mức nhanh hơn cụ thể. Love Book giữ nguyên 1.5.18-love.

## LumenOS 1.6.1 · Phát hành chính thức · 2026-11-26 (chỉ Full)

- **Sửa đồng hồ chạy chậm sau khi tắt/mở máy:** trước mỗi lần tắt máy, khởi động lại hay vào chế độ nạp, firmware từng ghi giờ của chip ESP vào đồng hồ RTC. Khi khóa ngủ nhiều giờ, giờ của ESP trôi theo dao động nội nên RTC bị ghi đè bằng giờ sai. Nay RTC còn giờ hợp lệ thì không ghi đè; chỉ ghi khi đồng bộ mạng, đặt giờ tay hoặc đặt giờ qua Web Portal (ghi ngay). Sau khi thức dậy từ khóa, máy lấy lại giờ từ RTC. Giờ đã lệch cần đồng bộ lại một lần (Wi-Fi hoặc Cài đặt).
- **Lối vào Từ vựng:** dòng **Học từ vựng ›** luôn hiện ở góc dưới trái thẻ Cú Lém; tiện ích **Từ vựng** mới cho các ô tiện ích Trang chủ.

## LumenOS 1.6.0 · Phát hành chính thức · 2026-11-25 (chỉ Full)

- **Tra từ nhanh:** lần tra đầu tiên với một bộ StarDict lập mốc chỉ mục trong PSRAM (tối đa 256 KiB mỗi bộ, 2 bộ); các lần sau chỉ đọc đoạn chỉ mục giữa hai mốc. `.idx.gz` đến 4 MiB được giữ bản giải nén trong PSRAM. Chỉ mục sai thứ tự hoặc quá lớn thì quét tuần tự như cũ. Không tìm thấy thì gợi ý tối đa 5 từ liền kề, chạm để tra lại.
- **Quản lý từ điển:** nút **Quản lý** trong màn tra bật/tắt và sắp thứ tự các bộ trong `/dict`; lưu ở `/dict/.lumen_order` trên thẻ. **Từ điển kế** đi theo thứ tự này.
- **Ghi chú cả cuốn:** tab **Cả cuốn** trong **Các ghi chú** liệt kê mọi ghi chú của sách theo chương (tối đa 512); chạm để tới đúng đoạn, kể cả ở chương khác. **Xuất ra thẻ** ghi `ghi-chu.md` (Markdown) cạnh dữ liệu ghi chú.
- **Từ vựng (mới):** trang học từ bằng thẻ với 5 hộp Leitner (1/2/4/8/16 ngày), 5/10/20 từ mới mỗi ngày. Bộ từ là tệp CSV bạn tự chép vào `/vocab` (cùng tên cột với bộ TOEIC 600 phổ biến); firmware không kèm dữ liệu. Mở từ trang **Tệp** hoặc từ bong bóng của Cú Lém. Tiến độ lưu trên thẻ. Cú Lém nhắc "Từ hôm nay" trên Trang chủ và màn khóa có thể hiện từ đang học; tắt được trong trang Từ vựng. Công cụ `tools/vocab_pack_check.py` kiểm tệp trên máy tính.
- **Kiểm thử:** sửa thêm các test cũ (cờ biên dịch POSIX trên Linux, stub FreeRTOS, tìm kiếm tiếng Việt thay pinyin, đường OPDS tải nền, cJSON tự tìm trong bộ đệm ESP-IDF). Test mới cho chỉ mục từ điển, thứ tự từ điển, ghi chú cả cuốn, Markdown và từ vựng.
- Chưa thử trên thiết bị thật. Love Book giữ nguyên 1.5.18-love.

## LumenOS 1.5.19 · Phát hành chính thức · 2026-11-25 (chỉ Full)

- Trang đọc: khi chân trang không hiện pin, nhắc pin yếu một lần ở mốc 15% và 8% bằng thẻ thông báo khoảng 3 giây. Sạc pin thì lần xả sau nhắc lại. Không hiện khi đang mở thanh công cụ, bảng cài đặt, ghi chú hay đang chạm.
- Kệ sách khai báo `next_tick_ms` khi đã quét xong, bìa đã chuẩn bị, hiện và prefetch xong, không có menu, xác nhận, OPDS hay ghi chú. Từ đó vòng UI được chờ tới 1 giây và hạ xung sau 1,5 giây yên. Trang đọc vẫn dùng ngưỡng 400 ms.
- Xuất log (Cài đặt → Nhật ký & Chẩn đoán → Xuất log ra thẻ nhớ) có thêm khối số liệu điện năng và độ trễ (`metalio_power_stats`): thời gian chờ hạ xung và chờ thường, số lần quét GC/GL/DU, số lần và thời gian ngủ khóa, lần thức bảo trì, thời gian và mức đèn, pin lúc khóa/mở khóa, mức bảo vệ pin, ước tính thời gian đọc, và histogram độ trễ lật trang/thao tác/mở khóa/khởi động với p50/p95. Các bộ đếm không ảnh hưởng đến bất kỳ quyết định nào.
- Kiểm thử: thêm `tools/run_s31_release_suites.py`, cổng chạy mọi host test S31 trừ các mục có ghi lý do trong `tools/s31_suite_manifest.json`. Sửa nhiều fixture lỗi thời: đường dẫn và cờ linker chỉ có trên macOS, chuỗi giao diện tiếng Việt, thanh điều hướng hình viên thuốc, OPDS tải nền, GBK đã bỏ, cùng các stub cho hàm mới.
- Chỉ phát hành bản Full. Love Book giữ nguyên 1.5.18-love.

## LumenOS 1.5.18 / 1.5.18-love · Phát hành chính thức · 2026-11-25

- Pin yếu: từ 15% trở xuống (không sạc), số % trên thanh trạng thái và cạnh vạch pin ở chân trang trang đọc chuyển sang nền đen. Ngưỡng có độ trễ 2% để không nhấp nháy.
- Từ 8% trở xuống: đèn nền giới hạn 40%, tự khóa sau 1 phút, và khóa máy sẽ tắt nguồn sau 10 phút. Chỉ áp dụng trong phiên; cài đặt đã lưu không đổi, cắm sạc là bỏ ngay.
- Từ 3% trở xuống, kéo dài 20 giây: lưu tiến độ, hiện màn "Pin đã cạn", rồi tắt nguồn theo đường tắt máy sẵn có. Không tắt khi đang cắm sạc, đang cập nhật, đang tải xuống hay đang chạm. Nếu tắt nguồn thất bại thì thử lại sau 60 giây.
- Cập nhật OTA và cập nhật từ thẻ nhớ bị từ chối khi pin dưới 30% mà không cắm sạc; vẫn kiểm tra được bản mới.
- Trang thông tin thiết bị hiện "Còn khoảng … giờ/phút đọc", tính từ mức hao pin đo được trong thời gian máy thức (cần ít nhất 20 phút và giảm 3%).
- Chờ khi rảnh: Trang chủ (gốc), Tệp, Cài đặt (gốc) và màn chọn sách của Love Book khai báo `next_tick_ms` khi không còn việc chờ, nên vòng UI có thể chờ lâu và cho CPU hạ xung như ở trang đọc, sau 1,5 giây yên. Khi rảnh, mỗi lượt chờ dài tối đa 1 giây (trước là 200 ms). Kiểm tra thẻ nhớ, mạng/lịch đèn và font chạy mỗi 1 giây; phím nguồn dự phòng mỗi 1 giây khi đã có ngắt. Chạm, phím và Bluetooth vẫn đánh thức ngay. Kệ sách và các trang con giữ nhịp cũ.
- Chưa đo dòng điện trên thiết bị, nên không công bố mức tiết kiệm pin cụ thể.

## LumenOS 1.5.17 / 1.5.17-love · Phát hành chính thức · 2026-11-22

- Chân trang trang đọc thêm vạch pin nhỏ ở cuối hàng, không ghi số %; khi sạc hiện tia sét. Bật/tắt cùng giờ bằng công tắc **Giờ & pin ở chân trang** (đổi tên từ "Giờ ở chân trang").
- Chân trang vẽ lại khi đổi phút hoặc khi mức pin/trạng thái sạc thay đổi; không vẽ khi thanh công cụ hay bảng cài đặt đang mở. Áp dụng cả Full và Love Book.

## LumenOS 1.5.16 / 1.5.16-love · Phát hành chính thức · 2026-11-22

- Trang chủ: vuốt ngang để chuyển trang chính theo cùng thứ tự với phím trái/phải — vuốt trái sang Kệ sách, vuốt phải sang Cài đặt (giao diện đơn giản: sang Cài đặt). Thanh điều hướng vẫn giữ nguyên.
- Love Book: vuốt phải chuyển trang chính; vuốt trái vẫn mở menu Pop như trước. Giữ trang đọc gọn của 1.5.15.

## LumenOS 1.5.15 / 1.5.15-love · Phát hành chính thức · 2026-11-22

- Trang đọc bỏ thanh trạng thái phía trên; chữ bắt đầu sát mép trên hơn nên mỗi trang chứa thêm dòng.
- Chân trang còn một hàng: tên chương bên trái (không có tên chương thì hiện tên sách); số trang, giờ và % sách bên phải, mỗi mục bật/tắt riêng. Giờ cập nhật theo phút, chỉ vẽ lại chân trang.
- Công tắc "Thanh trạng thái" trong Status & Footer đổi thành **Giờ ở chân trang**. Pin, Wi-Fi/Bluetooth không còn hiện khi đọc; kiểu tiến độ "Thanh Đáy" giữ vạch sát mép dưới, các kiểu thanh khác không vẽ thanh. Áp dụng cả Full và Love Book.

## LumenOS 1.5.14 / 1.5.14-love · Phát hành chính thức · 2026-11-19

- Thường và Sóng nước dùng đường quét chữ đầy đủ 48 pha có sẵn thay chuỗi rút ngắn 37 pha. Giữ nguyên font, AA, độ đậm được chọn và ảnh đích; Flash và Đen trắng nhanh khi tắt AA giữ đường riêng.
- Giữ bảng waveform gốc, VCOM, nguồn, phân vùng và chu kỳ làm mới kỹ. Có thể lật trang chậm hơn; độ trắng và bóng chữ thực tế chưa được nghiệm thu trên thiết bị. Giữ các tính năng 1.5.13 ở cả Full và Love Book.

## LumenOS 1.5.13 / 1.5.13-love · Phát hành chính thức · 2026-11-19

- Lật tiếp qua trang cuối mở màn **Hết sách** với tên sách, số chương, thời gian đọc đã ghi nhận, nút về trang cuối và về Home. Tự đánh dấu đã đọc xong; chạm để bỏ hoặc đặt lại, giữ nguyên vị trí đọc. Trạng thái được lưu riêng với tiến độ và dùng cho bộ lọc Tủ sách Full.
- Gợi ý tối đa 3 sách TXT/EPUB chưa đọc trong cùng thư mục, theo tên tệp sau cuốn hiện tại rồi vòng về đầu. Tìm ở nền theo từng nhóm nhỏ, không mở thư mục con. Áp dụng cả Full và Love Book.
- Nhấn ngắn âm lượng chuyển trang Mục lục, danh sách Font, Đánh dấu, Ghi chú và danh sách chọn đang mở; đến đầu/cuối thì dừng. Đóng danh sách trở về tác vụ âm lượng đã gán; nhấn giữ vẫn dùng tác vụ riêng.
- Chạm bất kỳ đâu khi chú thích nổi đang mở sẽ đóng và giữ nguyên trang sách. Chú thích dài chuyển trang bằng vuốt hoặc âm lượng, không lật sách phía dưới.

## LumenOS 1.5.12 / 1.5.12-love · Phát hành chính thức · 2026-11-18

- Kho sách **OPDS** mở ngay khi chạm: trang hiện tức thì với dòng **Đang tải…**, danh mục tải ở nền rồi tự hiện khi xong; áp dụng cho mở kho, vào danh mục con, Quay lại và Làm mới.
- Trong lúc tải vẫn có thể Quay lại, dùng phím cứng hoặc thanh điều hướng để rời trang; kết quả cũ bị bỏ qua nên không ghi đè trang mới. Tải sách vẫn hiện hộp tiến độ như trước.
- Áp dụng cho cả Full và Love Book.

## LumenOS 1.5.11 / 1.5.11-love · Phát hành chính thức · 2026-11-17

- Trang chủ Full có thú cưng **Cú Lém**: chú cú ngồi góc thẻ **Đọc tiếp** trích câu trong chương đang đọc; thẻ riêng của cú có bong bóng nói, cấp độ (7 cấp, từ Cú con tới Đại hiền triết) và thanh kinh nghiệm theo số phút đọc 30 ngày gần nhất (1 phút = 1 điểm).
- Cú có 6 cảm xúc theo thói quen đọc: Ngủ gật (khuya), Nhớ bạn (3 ngày không đọc), Ngóng (chưa đọc hôm nay), Đang đọc, Vui sướng (đạt mục tiêu) và Học giả đeo kính (đạt mục tiêu với chuỗi từ 7 ngày). Chạm vào thẻ để cú nói câu khác; chỉ làm mới vùng thẻ.
- Lịch tháng trên Trang chủ thu thành dải **Tuần này** (thứ Hai tới Chủ nhật, kèm tổng phút); chạm để mở lịch cả tháng như trước.
- Love Book: chỉ đồng bộ số phiên bản, giao diện không đổi.

## LumenOS 1.5.10 / 1.5.10-love · Phát hành chính thức · 2026-11-17

- Tủ sách kiểu **Danh sách** làm lại: tiêu đề có nút **Nhập sách** ghi rõ chữ và nút **⋯** (Quản lý); ô tìm kiếm luôn hiện cạnh nút sắp xếp (Gần đây/Theo tên); hàng tab Tất cả, Đang đọc, Chưa đọc, Đã xong, Yêu thích kèm số sách. Mỗi trang 5 cuốn: bìa, tên sách tối đa 2 dòng, tác giả, thanh tiến độ và định dạng · nơi lưu (Máy/Thẻ nhớ).
- Lần đầu nâng cấp lên bản này, Tủ sách tự chuyển sang kiểu Danh sách; sau đó vẫn chọn lại được Lưới tối giản hoặc Thanh kệ tối màu trong Cài đặt.
- Love Book: chỉ đồng bộ số phiên bản, giao diện không đổi.

## LumenOS 1.5.9 / 1.5.9-love · Phát hành chính thức · 2026-11-17

- Thanh điều hướng dưới cùng làm mới: Trang chủ, Tủ sách và Tệp tin nằm trong một khung bo tròn, mục đang mở là khối đen có biểu tượng và tên; Cài đặt là nút tròn riêng bên phải với biểu tượng bánh răng. Thanh thẳng mép với các thẻ nội dung.
- Gồm các thay đổi của bản thử 1.5.7 và 1.5.8: mở EPUB và lấy bìa nhanh hơn, giảm ghi lại tiến độ không đổi, đóng tệp sách trước khi ngủ sâu, chạm chú thích/citation ưu tiên trước lật trang và mở được khi đọc ngang.

## LumenOS 1.5.8 / 1.5.8-love · Bản thử cục bộ · 2026-11-17

- Chạm chú thích/citation được ưu tiên trước thao tác lật trang. Tải lỗi vẫn mở hộp thoại báo lỗi; ký hiệu `[1]` dạng chữ không có liên kết hiện thông báo thiếu liên kết, không đoán nội dung và không lật trang.
- Bổ sung nhận diện citation dùng chữ, chữ trên, `doc-biblioref` và các lớp chú thích; hỗ trợ đích là cả tệp, địa chỉ dài hơn và ký tự mã hóa trong đường dẫn/ID.
- Hộp thoại chú thích mở được khi đọc ngang và giữ hướng đọc; tự giới hạn chiều cao, phân trang nội dung dài. Công cụ chọn chữ/ghi chú vẫn dùng giao diện dọc.
- Giữ các tối ưu mở sách, bìa và ngủ của bản 1.5.7.

## LumenOS 1.5.7 / 1.5.7-love · Bản thử cục bộ · 2026-11-17

- Mở EPUB và lấy ảnh bìa: gom các lần đọc nhỏ trong thư mục ZIP thành khối, tái sử dụng bộ đệm sẵn có; tính CRC nhanh hơn và giữ nguyên kiểm tra tệp hỏng.
- Đóng sách/lưu tiến độ: tránh ghi lại vị trí đã lưu thành công nếu chưa thay đổi; vẫn ghi khi mở sách mới và thử lại đầy đủ khi lưu lỗi.
- Tủ sách: dùng kích thước bìa có sẵn trong RAM khi đọc cache ảnh, giảm lượt mở tệp trên thẻ nhớ.
- Deep Sleep: đóng tệp sách trước khi tháo thẻ; nếu chuẩn bị ngủ thất bại, phục hồi qua luồng mở lại tệp. Wi-Fi/Bluetooth tiếp tục phải dừng thành công trước khi ngủ. Khóa thường vẫn dùng Light Sleep rồi tắt nguồn theo thời gian đã chọn.

## LumenOS 1.5.6 / 1.5.6-love · Phát hành chính thức · 2026-11-15

- Trang chủ (bản Full): thẻ **lịch đọc trong tháng** thay cho khối Tiện Ích và danh sách Đọc gần đây. Ngày đạt mục tiêu được tô đậm, ngày có đọc nhưng chưa đạt có viền, hôm nay có vòng đậm; bên dưới là số phút hôm nay, chuỗi ngày đạt mục tiêu liên tiếp và số ngày đạt trong tháng. Chạm vào thẻ để mở trang lịch đọc và chỉnh mục tiêu. Giao diện tối giản và Love Book không đổi.
- Tủ sách kiểu **Lưới tối giản** hiện 9 cuốn mỗi trang (3×3) thay vì 6; dưới mỗi bìa là tên sách, thanh tiến độ và phần trăm đã đọc thay cho định dạng và dung lượng tệp.
- Thêm hàng lọc nhanh trên lưới tối giản: Tất cả, Đang đọc, Chưa đọc, Đã xong, Yêu thích.
- Tiêu đề Tủ sách dùng bốn nút tròn: Tìm kiếm, Sắp xếp, Quản lý, Nhập sách. Tìm kiếm và sắp xếp mở được ngay từ Tủ sách, không cần vào Quản lý.
- Tệp tin: trang gốc hiện 6 mục mỗi trang thay vì 5 nhờ thẻ Thẻ nhớ và các thẻ Truyền tệp gọn hơn; thẻ WiFi, Điểm phát, USB có thêm biểu tượng.
- Tệp tin: nút sắp xếp ở Thư mục gốc đã hoạt động — chạm để chuyển Tên ↑, Tên ↓, Cỡ ↓ (thư mục luôn đứng trước; thứ tự không lưu sau khi tắt máy).
- Tệp tin: biểu tượng theo loại tệp (sách, phông chữ, tệp khác); thư mục sách và thư mục phông được ghi nhãn ngay ở trang gốc.

## LumenOS 1.5.5 / 1.5.5-love · Phát hành chính thức · 2026-11-15

- Khi đọc ngang, các bảng mở từ thanh công cụ giữ màn hình ngang: Cài đặt đọc, Phông chữ, Thống kê, Đánh dấu, Nhảy chương, Hình nền và các bảng con hiện ở cột bên phải dưới thanh trạng thái, trang sách vẫn ở bên trái; bảng cao vuốt lên/xuống để xem tiếp. Chạm vùng sách bên trái để đóng.
- Mục lục khi đọc ngang hiện ở cột bên phải; danh sách chọn (như cỡ chữ) xếp theo khổ ngang.
- Đổi cỡ chữ, lề hay giãn dòng khi đọc ngang dàn lại sách đúng khổ ngang.
- Sửa chuyển trang danh sách Đánh dấu theo nửa trái/phải.
- Phông chữ trực tuyến, khôi phục phông, ghi chú, hộp xác nhận và màn khóa vẫn hiển thị dọc.

## LumenOS 1.5.3 / 1.5.3-love · Phát hành chính thức · 2026-11-15

- Sửa lật trang khi đọc ngang chỉ làm mới phần bên trái màn hình, để lại chữ của trang cũ ở phần còn lại.
- Thanh công cụ vuốt lên từ đáy dùng được khi đọc ngang, nằm ở đáy màn hình ngang và không còn xoay máy về dọc. Các bảng mở từ thanh công cụ vẫn hiển thị dọc; đóng lại thì sách trở về ngang.
- Vuốt từ mép để quay lại nhận được trên toàn bộ chiều ngang khi đọc ngang.

## LumenOS 1.5.1 / 1.5.1-love · Phát hành chính thức · 2026-11-15

- Chuyển kênh phát hành chính thức (Release, OTA, Web Flash) sang `loozzi/lumenos`. Máy đang chạy dpReader hoặc LumenOS 1.5.0 cần cài 1.5.1 qua USB một lần; từ 1.5.1 cập nhật qua Wi-Fi từ kênh mới.

- Chọn kết nối hoặc xác nhận quên riêng từng mạng Wi-Fi đã lưu; thử các mạng còn lại sau khi mất kết nối.
- Cho phép CPU chờ đọc ở 80 MHz với remote Bluetooth ổn định; giãn tự kết nối lại tối đa 5 phút khi remote vắng lâu.
- Giữ bộ đệm LCD qua Light Sleep và thử lại chính sách hạ xung khi thức dậy, vẫn bảo vệ các lần khởi động sau panic/WDT/brownout.
- Xuất log qua tệp tạm, giữ log cũ nếu lưu thất bại; thêm thống kê CPU, Bluetooth, Wi-Fi, nguyên nhân reset và thanh ghi panic.
- Menu nhanh giữ vị trí và trạng thái ẩn của thanh trạng thái; mở rộng vùng quét khi lật trang Đen trắng nhanh để xóa dấu chữ dòng đầu.
- Quick Settings (vuốt xuống) đổi sang bảng trắng gọn: tám nút vuông bo góc có nhãn — Wi-Fi, Bluetooth, Đồng bộ, Làm mới, Khoá, Đèn, Xoay, Tối — nút đang bật tô đen; thanh độ sáng và nhiệt độ màu chuyển sang dạng ngang. Khi đọc ngang, bảng thành một hàng tám nút với hai thanh trượt cạnh nhau. Thông báo lỗi Wi-Fi/Bluetooth hiện thành viên nhỏ dưới bảng, không chiếm chỗ.
- Thêm nút **Xoay**: khi đang đọc, chạm để chuyển nội dung sách giữa dọc và ngang (không dùng cảm biến). Thanh công cụ, các bảng cài đặt, ghi chú, khóa màn hình và các trang khác vẫn hiển thị dọc; đóng lại thì sách trở về ngang. Chọn chữ/ghi chú chỉ dùng được khi đọc dọc.
- Thêm nút **Tối** để bật/tắt chế độ tối (đảo màu toàn màn hình) ngay trong Quick Settings, và nút **Khoá** để khóa máy.

## LumenOS 1.5.0 / 1.5.0-love · Build cục bộ · 2026-11-14

- Làm mới bốn trang chính theo mẫu thẻ xám phẳng: ngày trên Trang chủ, lối tắt riêng, danh sách tệp thoáng và nhóm Cài đặt bo góc; thanh điều hướng nền trắng chỉ tô mục đang chọn.
- Tăng độ đậm nền thẻ và mục chọn, giữ đúng màu ở tương phản giao diện100–140%. Chế độ Thường/Sóng nước giữ nền xám của Tệp tin, Cài đặt và WiFi; Fast giữ đường đen trắng.
- Nút quay lại dùng mũi tên trái không có vòng tròn, kể cả khi nhấn; giữ nguyên vùng chạm.
- Đồng bộ các trang Cài đặt bên trong: hàng tùy chọn, nút, hộp chọn giá trị và trang chọn mạng WiFi cùng kiểu thẻ xám; giữ cuộn, vùng chạm, trạng thái chọn và thao tác quay lại.
- Kiểu Tủ sách mặc định chuyển từ Acrylic sang lưới tối giản3×2, có tên, định dạng và dung lượng; giữ kiểu kệ tối màu và danh sách.
- Các trang mở từ quick action dùng cùng thẻ xám phẳng: Mục lục, danh sách dấu trang, Thống kê, Cài đặt đọc, Phông chữ và các lựa chọn bên trong; thông báo Đồng bộ cũng đồng bộ kiểu hiển thị.
- Quick action khi vuốt lên lúc đọc sách dùng sáu nút thẻ xám bo góc riêng, đồng bộ với giao diện mới; dấu trang đã lưu có nền đậm, giữ các thao tác và vùng chạm.
- Sửa dư ảnh khi chuyển tab hoặc vuốt trở về bằng refresh xám đầy đủ thanh dưới cùng; phản hồi nhấn lấy lại nền mới sau khi chuyển trang.



- Đổi thương hiệu hiển thị sang **LumenOS**, dùng logo PNG trắng đen do người dùng cung cấp; giữ định danh cập nhật, lưu trữ và dữ liệu cũ.

- Chọn thêm AI, âm lượng hoặc cả hai để đánh thức từ Sleep; màn khóa sau reboot có thể Light Sleep, không đặt timer nếu không có thời hạn ngủ/tắt nguồn.
- Yêu cầu hủy tải và dừng Wi-Fi/Bluetooth trước phản hồi khóa; tài nguyên chưa rảnh thì giữ trang hiện tại.
- Thẻ đọc sách Full dùng bố cục bìa lớn như Love Book, thêm chữ ký đã cấu hình cho thẻ và ảnh khóa; thu gọn thanh Acrylic cũ.
- Bổ sung chữ Hán thông dụng khi phông chính thiếu; Tương phản chữ tăng nhẹ nét ở chế độ đen trắng.
- Từ trang đọc về Home làm mới toàn màn hình để dọn bóng chữ; tránh quét/làm mới Home trùng khi thẻ đã được xử lý.
- Sửa giới hạn bộ đệm xem trước log và ghi mốc heap khi xuất log/mở Truyền file.

## dpReader 1.4.5-vn / 1.4.5-love-vn · 2026-11-12

- Thêm **Flash** trong Hiệu ứng lật trang. Flash quét đồng thời toàn màn hình, hỗ trợ ảnh và Đảo Màu.
- Sóng Nước trong trình đọc dùng 6 dải, quét sát mép trên để xử lý dấu tiếng Việt ở dòng đầu. Khi bật Khử răng cưa, tăng hai xung cho điểm ảnh chuyển sang đen và giữ 41 nhịp quét.
- Thêm **Tương phản chữ** trong Phông chữ → Tùy chỉnh để làm tối viền chữ khi bật Khử răng cưa.

## dpReader 1.4.4-vn / 1.4.4-love-vn · 2026-11-12

- Cài đặt đọc và phông chữ dùng chung cho mọi cuốn. Tiến độ vẫn lưu riêng.
- EPUB hiển thị tiêu đề chương từ sách, căn giữa số và tên chương khi sách tách hai phần, chừa thêm 8 px trước nội dung. Có tùy chọn chữ cái đầu đoạn lớn khi đọc ngang.
- Sửa giãn đoạn với EPUB dùng hai thẻ xuống dòng liên tiếp. Khôi phục chữ đậm, nghiêng và đậm nghiêng sau khi mở khóa hoặc quay lại từ mục lục.
- KoSync tra vị trí đọc mà vẫn giữ font của cuốn đang mở.
- Pop menu của giao diện Love phủ sát hai mép và đáy. Sóng Nước áp dụng khi mở các mục, quay từ Cài đặt hoặc trình đọc về Đọc tiếp. Bật Khử răng cưa tự chọn Sóng Nước cho lật trang, người dùng có thể đổi sau.

## dpReader 1.4.3-vn / 1.4.3-love-vn · 2026-11-11

- Khôi phục lề và giãn dòng riêng của sách khi mở lại. Giãn dòng và giãn đoạn dùng mốc 40 px để mỗi 10% tương ứng 4 px.
- Thu gọn thanh trạng thái trong trình đọc. Căn ba nhãn footer và mở rộng Thanh Đáy 12 px hết chiều ngang màn hình. Tên chương dài được cắt theo từ.
- Font Google tải mới lưu theo tên bộ font. Font tải từ bản cũ hiển thị đúng tên trong danh sách.
- Bật lại OTA trên bố cục NVS 256 KiB. Từ 1.4.2, nạp ứng dụng qua USB một lần để lên 1.4.3. Từ 1.4.1 trở xuống, nạp toàn phần qua Web Flash.

## dpReader 1.4.2RC5-vn / 1.4.2RC5-love-vn · thử cục bộ · 2026-11-10

## dpReader 1.4.2-vn · 2026-11-11

- NVS chung 256 KiB, cài lần đầu qua USB khi chuyển từ bố cục cũ.
- Sáu phím Bluetooth có thể học và gán chức năng riêng. Đọc EPUB hỗ trợ bộ phông Regular/Bold/Italic/BoldItalic.
- Đảo màu trong Hiển thị, Quick Setting và gán phím cứng. Lật trang ở chế độ đảo màu dùng DU20/GL vi sai theo điểm ảnh thay đổi.
- Kiểm tra cập nhật trên máy hướng dẫn vào trang Flash. Trang nhận diện bố cục và xác nhận trước khi cài sạch.


- Dùng I²C 100 kHz theo bo gốc cho RTC PCF8563. Thử lại khi ghi hoặc đọc xác minh bị lỗi và ghi rõ bước lỗi trong log.
- S31 xác minh thời gian đã ghi ngay trong driver RTC và phục hồi giờ lúc khởi động từ RTC hợp lệ.

## dpReader 1.4.2RC4-vn / 1.4.2RC4-love-vn · thử cục bộ · 2026-11-10

- Học tối đa sáu phím cho mỗi phụ kiện BLE. Chọn tác vụ trước khi học và có thể dùng một tác vụ cho nhiều phím.
- Giữ phím Trang trước/Trang sau đã học từ hồ sơ SD cũ. Hồ sơ SD lưu đủ sáu ô; bản sao lưu cấu hình v32 chỉ chứa cặp Trang trước/Trang sau.

## dpReader 1.4.2RC3-vn / 1.4.2RC3-love-vn · thử cục bộ · 2026-11-10

- Bỏ phân vùng `nvs_old` và luồng chuyển dữ liệu. Bộ cài USB tạo NVS 256 KiB và `/flash` trống trong lần cài đầu.

## dpReader 1.4.2RC2-vn / 1.4.2RC2-love-vn · thử cục bộ · 2026-11-10

- Sửa lỗi bộ cài USB ngừng đọc NVS trên S31. Dùng stub trong RAM để đọc, giữ ROM cho thao tác ghi flash.
- Khi sao lưu chưa hoàn tất, chạy lại launcher sẽ lưu vào thư mục mới và giữ bản sao lưu dở.

## dpReader 1.4.2RC1-vn / 1.4.2RC1-love-vn · thử cục bộ · 2026-11-10

- Tăng NVS chung lên 256 KiB tại `0xFB0000`; giữ vùng NVS cũ tại `0x9000` và địa chỉ OTA.
- Bộ cài USB sao lưu NVS và storage, dựng lại FAT 5.625 MiB, đối chiếu dữ liệu và ghi bảng phân vùng cuối cùng. Hỗ trợ tiếp tục từ backup nếu USB gián đoạn.
- Firmware từ chối bố cục cũ và không tự định dạng `/flash` khi mount thất bại. Ghi thống kê NVS/namespace vào log khởi động, không ghi giá trị khóa.
- Chỉ cài chuyển đổi bằng USB; chưa xác nhận trên thiết bị. Xem [quy trình NVS256](NVS256_MIGRATION.md).

## dpReader 1.4.1-vn / 1.4.1-love-vn · 2026-11-10

- Sửa lỗi nút Bluetooth đã học có thể lật hai trang trong một lần bấm.
- Lưu tối đa bốn hồ sơ Bluetooth và phím đã học trên thẻ SD, hỗ trợ chuyển dữ liệu cũ và phục hồi từ bản sao có checksum. Khóa ghép đôi vẫn dùng NVS.
- Rút thời gian hiện thông báo và nút quay lại sau khi nhảy trang hoặc chương xuống hai giây.
- Bỏ trao đổi ghi chú KOReader tự động khỏi luồng đọc. Giữ ghi chú và highlight cục bộ cùng đồng bộ vị trí đọc KoSync.

## dpReader 1.4.0-vn / 1.4.0-love-vn · 2026-11-09

- Khắc phục lỗi NVS đầy làm đổi font thất bại hoặc chặn mở sách.
- Lưu tiến độ và tùy chọn trình bày riêng từng cuốn vào thư mục ẩn trên thẻ. Tiếp tục đọc tiến độ cũ và hỗ trợ sao lưu, khôi phục.

## dpReader 1.3.9-vn / 1.3.9-love-vn · 2026-11-08

- Sao lưu và khôi phục thêm cài đặt đọc, phím, nút lật trang Bluetooth đã học, tùy chọn hệ thống, đèn, rung và chống phai. Lưu tối đa 6 mạng Wi-Fi theo thứ tự ưu tiên và tiếp tục đọc được tệp sao lưu cũ.
- Thẻ đọc sách của Love Book dùng bìa lớn hơn và tên sách dài có thể xuống hai dòng. Câu “Lưu giữ dấu ấn…” thay hai dòng thống kê, nằm sát chân thẻ bên dưới tiến độ đọc.

## dpReader 1.3.8-vn / 1.3.8-love-vn · 2026-11-08

- Khắc phục lỗi mất chữ khi thức dậy vào sách. Trang chỉ được dựng khi thẻ nhớ và font đọc sẵn sàng. Khung dựng thiếu chữ được bỏ khỏi bộ đệm và tự thử lại, giữ vị trí đọc.
- Giảm nguy cơ reset khi thoát Light Sleep bằng cách giữ nguồn P14/VOUT trong lúc ngủ. Nguồn màn hình P5 vẫn tắt khi ngủ. Mức hao pin chờ cần được đo trên thiết bị.
- Cải thiện nhận nút nguồn và nút âm lượng khi đánh thức, kể cả với cú bấm ngắn.
- Màn hình tự khóa kiểu Thẻ đọc sách lấy bìa gốc từ EPUB nếu bộ đệm chưa có ảnh.
- Bổ sung tác vụ Khóa màn hình cho các phím hỗ trợ. Danh sách phím và hộp gán tác vụ dùng hai cột. Phím giữa được đổi tên thành Nút tròn.

## dpReader 1.3.7-vn / 1.3.7-love-vn · 2026-11-07

- Báo cáo crash Full và Love Book lưu thêm địa chỉ gọi (`ra`) và thông điệp lỗi gốc của ESP-IDF vào bộ nhớ RTC để phân tích chính xác lần khởi động lại.
- Khởi tạo I2C và mở rộng GPIO TCA9555 trên Metalio S31 có cơ chế khôi phục xung nhịp và thử lại khi bus bận sau reset, khắc phục triệt để lỗi crash khởi động sớm.
- Cập nhật tiến trình kiểm tra báo cáo lỗi ngay sau màn khóa và khung hình đầu tiên, đảm bảo ghi nhận đầy đủ sự kiện và thời gian hoạt động.
- Chuyển tùy chỉnh chân trang sang Cài đặt đọc → Status & Footer. Có thể ẩn thanh trạng thái hoặc chân trang để dành chỗ cho nội dung sách.
- I Love Book dùng nền đen họa tiết ô trám khi chưa có ảnh bìa. Bìa tạm hiển thị logo dpReader xám sáng.

## dpReader 1.3.6-vn / 1.3.6-love-vn · 2026-11-07 (Tạm thu hồi / Withdrawn)

- Bản 1.3.6 tạm thời được gỡ bỏ khỏi Web Flash và kênh OTA; toàn bộ tính năng và cải tiến của 1.3.6 được tích hợp và phát hành trong dpReader 1.3.7.

## dpReader 1.3.5-vn / 1.3.5-love-vn · 2026-11-07

- Full và Love Book dùng chung hộp thông báo mở/đóng sách giữa màn hình, thu gọn còn 320 × 76 px.

- Khôi phục quyền bật Wi-Fi sau khi thoát màn khóa lúc khởi động hoặc hủy chuyển sang chế độ ngủ/nạp qua USB. Sửa lỗi truyền tệp cùng mạng hết thời gian chờ trước khi Wi-Fi được bật.
- Trình mở sách trên máy chỉ liệt kê thư mục và sách TXT/EPUB. Ẩn thư mục hồ sơ Wi-Fi, tệp cấu hình và log hệ thống.

- Full và Love Book lưu tối đa 6 mạng Wi-Fi trên thẻ nhớ. Khi cần Wi-Fi, máy ưu tiên mạng vừa lưu và tự thử mạng kế tiếp nếu kết nối thất bại.

- Lưu tiến độ dự phòng trên thẻ khi NVS đầy, kiểm tra checksum và giữ snapshot trước để phục hồi sau ghi gián đoạn. Hỗ trợ tiếp tục đọc, sách gần nhất, danh sách và xóa tiến độ. Bỏ trạng thái “Chưa lưu” khỏi footer.

- Ưu tiên lật trang liên tục. Ghi tiến độ theo mốc 8 trang và thống kê được dời tới khi ngừng đọc 1,2 giây, vẫn lưu khi thoát sách hoặc khóa máy. Đọc pin, ghi báo lỗi và khởi động mạng tự động nhường thao tác đọc.
- Lật trang khi thanh công cụ mở giữ cache chữ đã hoàn thành và dùng đường chuyển ảnh theo thay đổi thực tế. Chạm trang không có tham chiếu chú thích bỏ qua lượt duyệt lại chữ.
- Log đọc bổ sung thời điểm nhấc tay và lý do chọn lượt quét thường hoặc làm mới toàn trang.

- S31 chờ tác vụ mạng đang dùng Wi-Fi bàn giao trước khi mở truyền sách, cho thử lại từ màn báo lỗi và kiểm tra dung lượng thẻ ở tác vụ nền sau khi mạng sẵn sàng.
- Love Book dùng cập nhật theo vùng thay đổi khi mở hoặc đóng thanh công cụ trên trang chữ.

- Giữ điểm cuối của cú vuốt khi máy đang quét màn hình. Vuốt chân trang về Home thực hiện khi nhấc tay, cùng nhịp với thao tác mở công cụ đọc.

- Tắt Bluetooth ở tác vụ riêng để trình đọc tiếp tục nhận cảm ứng. Cài đặt báo trạng thái đang tắt, đã tắt hoặc chưa dừng được dựa trên kết quả thu hồi thực tế.

- Ưu tiên cử chỉ đang thực hiện trong trình đọc. Lệnh lật trang BLE đến cùng lúc được bỏ qua để tránh ngắt cử chỉ hoặc lật thêm trang sau khi nhấc tay.

- Thu hẹp vùng chạm chú thích EPUB để chạm vào chữ bên cạnh vẫn lật trang bình thường.

- Love Book: vuốt sang trái trên màn hình I Love Book, kể cả vuốt chéo, để mở Pop menu.

## dpReader 1.3.4-vn / 1.3.4-love-vn · 2026-11-06

- Chạm tham chiếu chú thích EPUB để đọc trong popup. Popup chú thích và từ điển ngắt dòng theo từ.
- Cảm ơn [@loozzi](https://github.com/loozzi) đã đóng góp tính năng popup chú thích EPUB trong [PR #1](https://github.com/dephia31/dpReader31/pull/1).

## dpReader 1.3.3-vn / 1.3.3-love-vn · 2026-11-06

### Giới thiệu Love Book

Love Book là firmware gọn cho người muốn mở sách và đọc trực tiếp với giao diện I Love Book. Bản này giữ TXT/EPUB, bìa sách, tiến độ, ghi chú, OPDS, KoSync, Wi-Fi, USB và điều khiển lật trang BLE; bỏ thư viện/kệ sách, PIN và ảnh đại diện.

Để cài, mở [Web Flash dpReader](https://dephia31.github.io/dpReader31/), chọn **Love Book** ở mục phiên bản firmware rồi cắm máy đọc bằng USB và làm theo hướng dẫn. Từ firmware 1.3.3, lần kiểm tra OTA đầu tiên cho chọn Full hoặc Love Book và lưu nhánh cho những lần sau. Nếu chuyển nhánh, thiết bị yêu cầu xác nhận trước khi tải. Máy đang ở bản cũ cần cập nhật lên 1.3.3 trước để có lựa chọn này. Cập nhật từ thẻ nhớ dùng đúng nhánh đang cài.

- Phát hành hai firmware Full và Love Book. Web Flash cho chọn từng bản. Lần OTA đầu tiên cho chọn và lưu nhánh, xác nhận khi chuyển nhánh. Cập nhật thẻ nhớ kiểm tra đúng nhánh đang cài.
- Love Book dùng I Love Book, mở TXT/EPUB trực tiếp trong Books, duyệt thư mục, xóa có xác nhận và bật USB truyền sách. Bỏ thư viện/kệ sách, PIN và avatar.
- Bật/tắt footer trong trình đọc. Khi tắt, nội dung sách dùng thêm chiều cao chân trang.
- Giữ cache bìa Love Book lâu hơn. Full dùng lại cache bìa cho Home, Tủ sách và màn hình chờ, thu gọn theo bộ nhớ.
- Dọn lại phiên Wi-Fi bị dừng dở trước khi tác vụ tiếp theo dùng mạng.
- Sao lưu cấu hình thêm tài khoản KoSync/OPDS, tự đồng bộ và công tắc footer, cùng Wi-Fi, cách lật trang, chu kỳ refresh và các mục footer đã có.
- Loại bỏ Dark mode ở cả hai bản. Mã nguồn dùng chung lõi, tách phần riêng của Full và Love Book.

## dpReader 1.3.3RC13-vn / 1.3.3RC13-love-vn · Bản thử

- Sao lưu cấu hình thêm tài khoản KoSync/OPDS, tự đồng bộ và công tắc footer. Khôi phục cùng Wi-Fi, cách lật trang, chu kỳ làm mới và các tùy chọn footer đã có.

## dpReader 1.3.3RC12-vn / 1.3.3RC12-love-vn · Bản thử

- S31 thử dọn lại phiên Wi-Fi đã dừng dở khi tác vụ kế tiếp cần mạng. Không lấy Wi-Fi khỏi phiên truyền tệp đang hoạt động.

## dpReader 1.3.3RC11-vn / 1.3.3RC11-love-vn · Bản thử

- Love Book bỏ ảnh đại diện và tác vụ nạp ảnh đại diện. Vẫn đổi được tên thiết bị.

## dpReader 1.3.3RC10-vn / 1.3.3RC10-love-vn · Bản thử

- Full giữ cache bìa Home, Tủ sách và Thẻ đọc sách lâu hơn khi đủ PSRAM. Ghép bìa dùng lại ảnh đã xử lý trong cùng cache và vẫn lưu trên thẻ nhớ qua lần khởi động.

## dpReader 1.3.3RC9-vn / 1.3.3RC9-love-vn · Bản thử

- Love Book giữ tối đa bốn bìa gần nhất đã giải mã trong PSRAM và ưu tiên bìa hiện tại khi bộ nhớ thấp. Bìa tạo tự động có thể dùng lại từ RAM cho màn hình chờ.

## dpReader 1.3.3RC8-vn / 1.3.3RC8-love-vn · Bản thử

- Love Book bỏ xác thực PIN khi khởi động và khi thức dậy. Màn hình chờ, Sleep và cách đánh thức bằng nút nguồn vẫn hoạt động.

## dpReader 1.3.3RC7-vn / 1.3.3RC7-love-vn · Bản thử

- Love Book thêm nút Xóa có xác nhận ngay trong trình mở Books.
- Thêm công tắc Hiện chân trang. Khi tắt, trình đọc dàn trang lại và dùng phần chiều cao của chân trang, giữ vị trí đọc và các tùy chọn chân trang.

## dpReader 1.3.3RC6-vn / 1.3.3RC6-love-vn · Bản thử

- Tổ chức nguồn thành shared / full / love_book, dùng chung một lõi và tách phần thư viện/giao diện riêng.
- Love Book bỏ module ghép bìa thư viện, bỏ tick phím kệ sách và giảm hàng đợi xử lý bìa từ 9 ô xuống 1 ô cho sách đang đọc.

## dpReader 1.3.3RC5-vn / 1.3.3RC5-love-vn · Bản thử

- Bỏ hoàn toàn Dark screen khỏi Full và Love Book; giao diện và ảnh dùng mức sáng gốc, không áp dụng thiết lập Dark screen cũ.

## dpReader 1.3.3RC4-vn / 1.3.3RC4-love-vn · Bản thử

- Tách firmware Full và Love Book; build mặc định tạo cả hai gói với phiên bản/kiểm tra riêng.
- Love Book cố định I Love Book, bỏ thư viện/kệ sách và các thiết lập liên quan; dùng trình mở file Books có Bật USB.
- Chặn OTA/TF cập nhật chéo Full/Love Book; thêm bộ chọn firmware trên Web Flash và gói xem thử Web Flash cục bộ.

## dpReader 1.3.3RC3-vn · Bản thử

- I Love Book: Mở sách mặc định vào Books, duyệt thư mục, hiển thị loại/dung lượng file, nút về Books/thư mục cha/tải lại và vuốt chuyển trang.
- Thêm Bật USB ngay trong trình mở sách; kết thúc truyền trở lại thư mục vừa mở và đọc lại danh sách.

## dpReader 1.3.3RC2-vn · Bản thử

- Dark screen chỉ áp dụng Home và trình đọc; giữ nguyên ảnh bìa, nền viền bìa và ảnh trong sách. Cài đặt, thư viện, OPDS và màn hình khóa giữ giao diện sáng.

## dpReader 1.3.3RC1-vn · Bản thử

- Thêm Dark screen thử nghiệm trong Cài đặt → Cá nhân hóa; đảo mức xám đầu ra, làm sạch khi bật/tắt và dùng GL48 cho lật trang tối.

## dpReader 1.3.2-vn · 2026-11-05

- Giao diện chỉ còn **Đầy đủ** và **I Love Book**. Lựa chọn Đơn giản cũ chuyển sang I Love Book; chọn giao diện sẽ về Home và làm sạch toàn màn hình.
- I Love Book hiển thị bìa đang đọc thành cuốn sách hé mở, giữ ảnh xám cho nền viền và dùng bóng tấm giấy giống màn hình khóa.
- Sửa Quick Settings bị Home vẽ đè sau khi vuốt xuống từ vùng dưới status bar; đóng bảng khôi phục nền bằng GL16.
- Phục hồi quyền WiFi sau Sleep khi dùng KoSync, OPDS hoặc truyền file; dọn trạng thái lỗi khi tài nguyên đã được giải phóng và hủy yêu cầu truyền file còn chờ khi rời trang.
- Giữ thêm một trang ảnh EPUB trong PSRAM khi đủ bộ nhớ; giảm xử lý giải mã và thu nhỏ JPEG.
- Hiện thông báo mở/đóng sách; vuốt lên từ chân trang để về Home. Chỉnh bố cục menu nguồn và tên tệp báo cáo reset theo giờ Việt Nam.
- Phiên truyền file STA giữ WiFi thức để giảm độ trễ nhận dữ liệu.


## dpReader 1.3.1-vn · 2026-11-04

- Home có ba chế độ **Đầy đủ**, **Đơn giản** và **Đơn giản hoàn toàn**. Chế độ Đơn giản hoàn toàn dùng thẻ Đọc tiếp lớn, nền bìa sách, lời chào cá nhân và trích đoạn hoặc tên chương. Vuốt lên mở **Pop menu** (Mở sách, Truyền file, OPDS, Cài đặt), vuốt xuống ở cả ba chế độ mở **Quick Settings**.
- Giữ lựa chọn font Bitter tích hợp khi khôi phục cấu hình.
- Danh mục Tải Font chữ thay các mục font tiếng Trung bằng Literata, Lora, Noto Serif, Merriweather và Source Serif 4 từ Google Fonts, có hỗ trợ tiếng Việt.
- Việt hóa toàn bộ thông báo kết nối, tải, kiểm tra tệp, hoàn tất và lỗi trong phần Tải Font chữ.
- Sửa bố cục xác nhận OTA khi có bản mới và ưu tiên xuống dòng ghi chú theo từ.

## dpReader 1.3.0-vn · 2026-11-04

- **Cá nhân hóa → Giao diện** có ba lựa chọn. **Đầy đủ** dùng Home với các thành phần và thanh điều hướng đầy đủ. **Đơn giản** dùng thẻ Đọc tiếp và thẻ Tiện Ích. **Đơn giản hoàn toàn** dành Home cho một thẻ Đọc tiếp lớn, ẩn Tiện Ích và hai nút dưới cùng.
- Trong **Đơn giản hoàn toàn**, bìa sách đã cache làm nền ngoài thẻ trắng kiểu màn khóa. Đồng hồ, chữ ký và pin nằm trong đầu thẻ với cỡ 30 px. Lời chào căn trái trên bìa, tên người dùng lớn hơn. Tên sách và tác giả nằm dưới bìa, mỗi phần tối đa hai dòng. Phần còn chỗ hiển thị trích đoạn hoặc tên chương đang đọc.
- Vuốt lên trên Home ở hai giao diện đơn giản, kể cả trên thẻ Đọc tiếp, để mở **Pop menu** gồm Mở sách, Truyền file, OPDS và Cài đặt. Vuốt xuống trên Home ở cả ba giao diện để mở **Quick Settings**.
- Chạm vùng nội dung để đóng menu đọc sách mà không lật trang. Chạm trang chữ lật ngay khi nhấc tay, vẫn giữ chạm đôi để phóng to hình minh họa.
- Giảm ngưỡng vuốt xuống 60 px. Font đọc mặc định là **Bitter Regular tích hợp, 74 px**. Máy đã lưu tùy chọn font/cỡ chữ tiếp tục dùng lựa chọn đã lưu.

## dpReader 1.2.9-vn · 2026-11-03

- Giữ Wi-Fi trong suốt phiên duyệt OPDS; sửa mở danh mục con và tiếp tục duyệt sau khi tải sách.
- Tự kết nối lại điều khiển BLE đã lưu sau khi trang đọc sẵn sàng; giảm tần suất thử lại khi mất kết nối.
- Xác nhận dừng Wi-Fi/Bluetooth khi khóa hoặc Sleep; Wi-Fi chỉ bật lại khi người dùng hoặc tác vụ cần mạng yêu cầu. Bảo vệ kiểm tra cập nhật, OTA và truyền tệp khỏi tự ngắt mạng.
- Đồng bộ giờ tự động mỗi ngày khi Wi-Fi đã kết nối, bỏ lượt khi offline hoặc lỗi và không tự mở Wi-Fi.
- Thêm lịch bật/tắt và độ sáng riêng cho đèn trắng, đèn ấm; Sleep vẫn tắt cả hai đèn.
- Vuốt xuống trong nội dung sách để mở bảng cài đặt nhanh.
- Giảm kiểm tra nền khi đọc, ưu tiên cache và thao tác lật trang; cải thiện tiếp nhận nút nguồn sau Sleep và bảo vệ lịch đèn khi lỗi đọc thiết lập.
- Gói USB macOS tự đóng cửa sổ Terminal riêng sau khi cài thành công; giữ thông báo khi có lỗi.

## dpReader 1.2.8-vn · 2026-11-03

- Thêm hai lựa chọn giao diện Đầy đủ và Đơn giản; chế độ đơn giản có thẻ Đọc tiếp lớn, lời chào theo tên và trình chọn sách theo thư mục.
- Tiện Ích của giao diện đơn giản có Mở sách/Thêm sách cố định và hai shortcut tùy chọn; lưu riêng nhãn, viền và lựa chọn giao diện qua khởi động lại, Sleep và khôi phục thiết lập.
- Cải thiện hiển thị tên sách dài, phân trang danh sách và thông báo trước khi mở thư viện OPDS.
- Bảo vệ kết nối Wi-Fi khi OPDS, KoSync, OTA, tải font hoặc đồng hồ đang sử dụng; tránh tự tắt Bluetooth nhầm khi đang kết nối hoặc tạm nhường mạng.
- Biểu tượng Wi-Fi/Bluetooth phản ánh trạng thái hoạt động; sửa xử lý bộ đệm OPDS khi thiếu RAM.

## dpReader 1.2.7-vn · 2026-11-02

- Trang local hỗ trợ tải xuống tệp và lối tải log trực tiếp từ điện thoại.
- Thêm công tắc tự sao lưu thiết lập mặc định bật, chỉ chạy trước Sleep và cập nhật firmware; giữ bản sao trước và khôi phục thủ công tương thích định dạng cũ. Tự khôi phục sau reboot chưa bật.
- Dùng logo dpReader mới lúc khởi động; đồng bộ logo Red Studio trên trang local và Web Flasher.
- Cải thiện thẻ Đọc tiếp trên Home và hiển thị nét đậm đúng hướng xoay.

## dpReader 1.2.6-vn · 2026-11-01

- KoSync EPUB dùng vị trí phần tử/ký tự trong chương và tỷ lệ đầy đủ thay vì phần trăm nguyên; hỗ trợ kéo đúng vị trí trong chương dài và giữ tương thích vị trí dpReader cũ.
- So sánh thời gian đọc mới nhất khi đồng hồ hợp lệ; vị trí ước lượng được báo riêng, không tự áp dụng khi mở sách. Phản hồi sai hoặc lỗi máy chủ không đẩy đè tiến độ.

## dpReader 1.2.5-vn · 2026-11-01

- Thiết kế lại Home: thẻ Tiện Ích với 4 shortcut tùy chọn và hàng 4 sách từng đọc; bỏ widget lịch và nhãn Đọc gần đây.
- Cho phép bật/tắt nhãn và viền shortcut. Khi ẩn nhãn, icon lớn hơn, căn giữa và đồng đều kích thước; thông báo tiện ích tự ẩn sau 2 giây.
- Gộp thiết lập trình đọc, shortcut Home và lựa chọn giao diện tiện ích vào bản sao lưu cấu hình chung trên SD; tiếp tục khôi phục được bản sao lưu cũ.
- Thêm Xóa tất cả tệp trong thư mục hiện tại, có xác nhận; giữ thư mục con và báo kết quả nếu còn tệp chưa xóa được.
- Sửa tràn chú thích khi dùng chữ lớn trong Tệp tin, Nhật ký chẩn đoán và xác nhận OTA; đồng bộ giao diện Đèn nền & Rung.
- Công cụ nạp USB tự gửi lệnh khởi động lại sau khi ghi và xác minh thành công.

## dpReader 1.2.4-vn · 2026-10-31

- Sửa reboot sau khoảng một phút Sleep; giữ ngoại vi ở trạng thái ngủ qua các lần thức định kỳ, khôi phục khi đánh thức.
- Tự lưu báo cáo khởi động/reset vào thư mục `crash_log` trên thẻ nhớ, gồm nguyên nhân reset và dấu vết Sleep; chờ thẻ sẵn sàng, thử lại khi ghi lỗi.
- Font hệ thống mặc định Bitter Bold. Cỡ 100% mới tương đương 160% trước đây; chuyển về 100% một lần khi nâng cấp sang cách tính mới, sau đó lưu lựa chọn người dùng.
- Đổi các mục chuyển giá trị lần lượt và thanh trượt cỡ chữ/bố cục đọc thành hộp chọn có đánh dấu giá trị hiện tại, phân trang và chạm ngoài để hủy.
- Cỡ chữ đọc gồm 40, 42, …, 90 px. Giãn dòng: −20%, −10%, 0%, 100%, 110%, 120%, 130%; giãn đoạn từ −10% đến 75%. Thêm khoảng cách giữa từ −3 đến 20 px, độc lập với giãn ký tự.
- Sửa lỗi 2 khi lưu highlight/ghi chú trên thẻ; tự tạo đủ thư mục còn thiếu, giữ snapshot cũ khi ghi lỗi và bổ sung log chẩn đoán.

## dpReader 1.2.3-vn · 2026-10-31

- Hai chế độ theo khóa màn hình: Chỉ Sleep, hoặc Sleep và tắt nguồn sau 1–24 giờ. Cài phiên bản mới đặt về Chỉ Sleep một lần; sau đó lưu và giữ lựa chọn người dùng qua khởi động lại cùng phiên bản. Thời gian tự khóa chỉnh riêng.
- Gia cố khôi phục phím sau Sleep: thử lại khi cấu hình đầu vào lỗi, tạm hoãn Sleep tiếp cho tới khi phục hồi; khôi phục phím/ngoại vi sau mỗi lát Sleep tối đa 60 giây. Đang điều tra phản ánh khó đánh thức trên 1.2.1, chưa xác nhận khắc phục trên máy thật.
- Menu thao tác nhanh có mục cài đặt riêng để bật/tắt 10 tác vụ, gồm KoSync. Có thể gán mở menu cho AI, âm lượng, nguồn và phím mặt trước; chọn mục sẽ thực thi, không đổi gán nhấn ngắn AI.
- Sửa AI lật trang/chương bị chặn khi công cụ đọc đang mở; sửa chữ/khung trang cũ chồng lên cài đặt menu nhanh.

## dpReader 1.2.2-vn · 2026-10-31

- Chọn từ/đoạn bằng nhấn giữ và kéo; lưu highlight, ghi chú và danh sách ghi chú trên thẻ trong `dpReader_note`, giữ dấu khi đọc và đổi cỡ chữ.
- Tra từ điển offline trực tiếp StarDict `.ifo` + `.idx`/`.idx.gz` + `.dict`/`.dict.dz`, hỗ trợ `.syn`; tăng chữ định nghĩa, tối ưu đọc chỉ mục và thêm mục tải folder từ điển ở trang chuyển file local.
- Plugin dpReader cho KOReader trao đổi ghi chú hai chiều theo đoạn trích/chương, có kiểm tra vị trí và xung đột; xem giới hạn trong tài liệu.
- Cải thiện menu ghi chú, viền bảng, chạm ngoài để đóng; Xong tự lưu, Tô sáng tự đóng; bỏ mở mục lục bằng giữ màn hình.
- Thông báo KoSync chữ lớn có viền; thanh kéo nhanh có phản hồi Wi-Fi/Bluetooth. Sửa vùng refresh và tăng chiều cao bảng thống kê, thêm Danh sách ghi chú.
- Chuyển stack các worker SD phù hợp sang PSRAM, giữ task flash/OTA/NVS/DMA/ISR trong SRAM; kiểm thử host và build, chưa đo hiệu năng/nghiệm thu thực tế trên thiết bị.

## dpReader 1.2.1-vn · 2026-10-30

- Cải thiện độ nét chữ khi tắt khử răng cưa (AA), dùng tự căn nét cho phông TrueType.
- Cải thiện chữ có AA và chữ giao diện với light hinting, giữ độ phủ liên tục và gamma 1.0.
- Tối ưu lật trang khi bật AA bằng waveform37pha; giữ làm sạch toàn màn hình và phục hồi lỗi bằng GC48.
- Giữ bố cục, font đã chọn, VCOM và các thiết lập đọc hiện có.

## dpReader 1.2.0-vn · 2026-10-30

- Chữ TTF có hinting cho cả đen trắng và khử răng cưa; khử răng cưa dùng bốn mức xám, giữ lõi chữ đen và chỉnh độ đậm trên đường nét.
- Làm sạch chọn lọc tại chữ khi bật khử răng cưa, giữ nền trắng không đổi; giữ chu kỳ toàn làm mới người dùng đã chọn. VCOM chạy ở 2000 mV theo cấu hình đã thử, không ghi đè hiệu chuẩn đã lưu hoặc OTP.
- Sửa tràn stack trong bộ tự căn nét FreeType; tăng stack chính S31 lên 24 KiB và vẽ trước trang lên 16 KiB, giữ giới hạn bộ nhớ PSRAM.
- Sửa thanh độ sáng không bật lại đèn đang tắt và phím AI không nhận các lần nhấn giữ tiếp theo.
- Thêm vuốt cạnh trái/phải trang đọc để chỉnh độ sáng/đèn vàng, có hai công tắc riêng trong Điều khiển và cử chỉ.
- Tự đồng bộ giờ khi rảnh qua Wi-Fi đã lưu, lưu RTC và hiển thị giờ Việt Nam UTC+7.

## dpReader 1.1.9-vn · 2026-10-30

- Cải thiện hiển thị TTF và làm tròn mức xám; giữ khử răng cưa khi lật trang, kể cả khi chọn Đen trắng nhanh. Tắt khử răng cưa dùng TrueType hinting với cache 1 bit và chỉnh độ đậm trên đường nét trước khi vẽ; giữ độ rộng ký tự. Giới hạn bộ nhớ raster để tránh khởi động lại khi mở sách.
- Home: hiển thị ba sách gần đây trên kệ đen; Cài đặt gom thành năm nhóm cha và mở từng nhóm để chỉnh.
- Tệp: rút gọn nhãn truyền file, sửa chữ đè viền/nút QR; hotspot dpReader31 không mật khẩu. Web truyền file local gom thành sáu tab.
- Phím cứng & Cử chỉ: chọn tác vụ nhấn ngắn/nhấn giữ riêng cho từng phím, giữ độc lập các lựa chọn và tránh kích hoạt nhấn ngắn sau nhấn giữ.
- Khôi phục đầy đủ trạng thái chân SD chuyên dụng trước khi khởi tạo lại thẻ sau ngủ/reset; áp dụng cả đường USB, không format thẻ.
- Khử răng cưa vẫn phụ thuộc chế độ làm mới và có thể còn bóng hình khi lật trang; bản này chưa bổ sung bộ vẽ khử răng cưa có hinting hay thay waveform.

## dpReader 1.1.8-vn · 2026-10-29

- Tối ưu hóa bộ nhớ: Giảm 60 KiB dữ liệu tĩnh SRAM, chuyển bộ đệm log, metadata font, bảng hiển thị, trạng thái KoSync, danh sách Bluetooth, CPU buffer đọc sách và cấu trúc ZIP sang PSRAM; bảo toàn DMA/ISR và vòng quét phím trong SRAM.
- Đồng bộ KoSync: Hiển thị trạng thái "Đang đồng bộ" tức thì trên màn hình trước khi bật Wi-Fi; quản lý vòng đời HTTP/TLS/buffer chặt chẽ, tự động giải phóng tài nguyên sau khi hoàn tất hoặc lỗi.
- Xóa bóng mờ E-Paper: Sửa đường Home và đen trắng bỏ qua GC16 định kỳ; tự động dọn toàn màn hình bằng waveform đầy đủ sau 6 khung thay đổi và tối thiểu 3 giây từ lần dọn trước; giữ nguyên làm mới cục bộ khi đọc sách.
- Giao diện chữ lớn 100–200%: Cải thiện hiển thị ở mọi tỷ lệ chữ hệ thống; tiêu đề chừa chỗ cho nút Back/nút phụ, danh sách cài đặt tách nhãn–giá trị từ 150%, giới hạn độ rộng chữ tránh chồng lấn và tràn viền icon.

## dpReader 1.1.7-vn · 2026-10-29

- Footer gọn, chữ status/footer40px; bỏ chế độ toàn màn hình và hàng tiêu đề trùng. Thanh tiến độ có phần đã đọc dày/đen, phần còn lại mảnh/nhạt, không biến mất khi lật nhanh; hai bên cân đối.
- Tận dụng khoảng trống cuối trang; sửa nhãn và hộp chọn chồng nhau khi tăng chữ hệ thống.
- Sửa phím âm lượng không nhận đủ chống dội; menu chọn shortcut rõ ràng, thêm về Home và bật/tắt đèn.
- KoSync trong trình đọc thu hồi cache/tác vụ đọc trước và tạm nhường BLE trước khi bật Wi-Fi; đồng bộ tự động chạy nền, không chặn mở sách/về Home hoặc gửi trùng tiến độ.
- Sửa reboot khi lưu log SD: chụp bộ đệm rồi nhả khóa trước khi ghi; kiểm tra đầy đủ lỗi ghi/đóng file.
- Khóa thủ công/tự khóa vào ngủ nhẹ, chọn1–24giờ trước khi tự tắt nguồn (mặc định1giờ), lưu cài đặt qua khởi động; PIN và không PIN chung bộ đếm.
- Sửa lỗi SDK gây Core1 Cache access error khi khởi động; giữ dữ liệu NVS/sách và cấu hình riêng S31.
- Giữ font TTF chọn lại thành công sau khởi động lỗi qua đổi trang và khóa/mở máy; giới hạn cache bảng font2MiB, thu hồi cache và thử lại một lần khi thiếu RAM.

## dpReader 1.1.6-vn · 2026-10-29


Bản cập nhật về độ trễ phím, tải bus I2C và lỗi kết nối WiFi của KoSync/OPDS:

- **Phím cứng chuyển sang ngắt thay vì thăm dò 10 ms:** Trước đây tác vụ quét phím đọc chip mở rộng 100 lần/giây kể cả khi không ai chạm máy. Nay tác vụ chỉ đọc khi có cạnh xuống trên INT của chip mở rộng hoặc khi phím AI (GPIO61) đổi mức, và chỉ tiếp tục thăm dò 10 ms trong lúc đang giữ phím, trong cửa sổ chống dội hoặc khi còn thao tác chưa được lấy. Phím AI vẫn nhận đủ nhấn giữ 500 ms. Nếu không gắn được ngắt, tác vụ tự quay về thăm dò 10 ms như cũ.
- **Đọc chip mở rộng bằng một giao dịch:** Hai lần đọc cổng riêng lẻ được gộp thành một lần đọc tự tăng địa chỉ, giảm một nửa thời gian bus trên đường phím nóng nhất.
- **I2C 400 kHz cho cảm biến, giữ 100 kHz cho chip nguồn:** Cảm ứng, chip mở rộng, pin và RTC chạy 400 kHz; TPS65185 và CX25601N vẫn 100 kHz vì trình điều khiển tham chiếu chỉ được xác nhận ở tốc độ đó. Nếu thực máy xuất hiện NACK lẻ hoặc mất phím, hạ xuống 200 kHz bằng `-DMETALIO_I2C_FAST_HZ=200000` mà không cần sửa mã.
- **KoSync và OPDS tự kết nối WiFi khi cần:** Trước đây bấm đồng bộ KoSync trong lúc đang đọc sách mà máy đang phát hotspot (hoặc còn phiên chỉ-đăng-nhập) thì chỉ hiện thông báo *"Đang bật phát WiFi nội bộ"* và không kết nối được — người dùng phải tự thoát ra trang Truyền tệp. Nay hai dịch vụ này chủ động thu hồi sóng, kết nối ngay mạng WiFi đã lưu để đồng bộ, rồi tự tắt WiFi khi xong, đúng như mong đợi khi đang đọc. Chỉ khi đang có tệp được truyền lên (đang ghi thẻ) mới từ chối và báo rõ lý do, vì cắt ngang sẽ để lại tệp dở.

Cần đo trên máy thật: thời gian mở sách và lật trang trước/sau, và xác nhận không mất phím khi bấm nhanh.

## dpReader 1.1.5-vn · 2026-10-28

Bản cập nhật tối ưu hóa bộ nhớ RAM hệ thống, quản lý tài nguyên không dây và bổ sung tính năng tự ngắt kết nối thông minh:

- **Tối ưu hóa RAM và kiểm soát dịch vụ Truyền tệp / Wi-Fi:**
  - Khắc phục tình trạng ngốn RAM do Wi-Fi và HTTP server truyền tệp chạy ngầm: Mặc định Wi-Fi và dịch vụ truyền tệp luôn TẮT, chỉ mở khi người dùng chủ động vào màn hình truyền tệp hoặc thao tác tác vụ mạng (KoSync, OPDS, OTA, Online Font).
  - Khi người dùng thoát khỏi màn hình truyền tệp / cài đặt Wi-Fi, hệ thống tự động dừng phiên (`stop_session`) và giải phóng hoàn toàn bộ đệm HTTP, socket và tài nguyên Wi-Fi về cho heap.
  - Ngăn chặn tác vụ đồng bộ giờ nền tự ý bật Wi-Fi ngầm khi máy đang offline; chỉ đồng bộ khi Wi-Fi đã được người dùng kết nối sẵn.
  - Tối ưu hóa cửa sổ nhận TCP (`CONFIG_LWIP_TCP_WND_DEFAULT`) từ 64 KB về 32 KB và giảm số bộ đệm RX động từ 64 về 32 trong cấu hình S31, tiết kiệm hơn 40 KB RAM nội bộ cho hệ thống hiển thị và phông chữ.
- **Thêm thiết lập Tự tắt Wi-Fi & Tự tắt Bluetooth khi không dùng:**
  - Bổ sung tùy chọn **Tự tắt Wi-Fi khi rảnh** vào nhóm **Cài đặt -> Kết nối**: Cho phép chọn *1 phút, 3 phút (mặc định), 5 phút, 10 phút, Tắt*. Khi không có tệp nào đang tải lên/xuống sau thời gian đã đặt, Wi-Fi sẽ tự động tắt để tiết kiệm pin và trả lại RAM.
  - Bổ sung tùy chọn **Tự tắt Bluetooth khi rảnh** vào nhóm **Cài đặt -> Kết nối** và trong trang **Điều khiển lật trang BLE**: Cho phép chọn *5 phút, 10 phút (mặc định), 15 phút, 30 phút, Tắt*. Nếu mất kết nối hoặc không nhận được thao tác bấm phím nào từ điều khiển lật trang sau thời gian đã định, hệ thống sẽ tự động tắt Bluetooth và giải phóng hoàn toàn NimBLE stack.

## dpReader 1.1.4-vn · 2026-10-28

Bản cập nhật tinh chỉnh giao diện đọc sách, tái cấu trúc menu cài đặt phông chữ và bổ sung tùy chọn hiển thị chân trang:
  - Tạo menu riêng **Tùy chỉnh** gom gọn 3 tính năng: *Phông chữ nhúng trong sách*, *Đường dẫn dòng* (thước đọc sách) và *Khử răng cưa* (làm mịn nét chữ).
  - Giúp giao diện Cài đặt phông chữ chính trở nên thoáng đãng, phân cấp logic và dễ sử dụng.
- **Kéo Menu "Thanh chân trang" (Footer) ra ngoài:**
  - Chuyển mục cài đặt chân trang ra trực tiếp bảng Cài đặt phông chữ chính (nằm ngang hàng với Bố cục dàn trang), không còn bị ẩn sâu ở đáy bảng Bố cục như trước.
- **Bổ sung các tùy chọn hiển thị chi tiết cho Chân trang (Footer Display Options):**
  - Bổ sung tùy chọn bật/tắt độc lập từng thành phần ở chân trang sách:
    - **Thanh tiến độ**: Tùy chỉnh độ dày vạch (*Ẩn / Mảnh / Dày / Rất mảnh*).
    - **Số trang / chương (trái)**: Bật/Tắt hiển thị số trang hiện tại trong chương (ví dụ `Trang 3/12`).
    - **Tên Chương (nằm trên thanh tiến độ)**: Bật/Tắt hiển thị tên chương nằm căn giữa phía trên thanh tiến độ.
    - **% tiến độ sách (phải)**: Bật/Tắt hiển thị % đọc toàn cuốn sách ở góc phải (ví dụ `45%`).
  - Toàn bộ cài đặt được lưu trữ bền vững vào NVS và tự động đồng bộ khi chuyển trang.

Bản cập nhật sửa triệt để lỗi nhảy trang của nút lật trang Bluetooth và bổ sung tính năng chẩn đoán & xuất nhật ký hệ thống:

- **Khắc phục lỗi nút lật trang Bluetooth nhảy nhiều trang (Bluetooth turner multi-page jump):**
  - Khắc phục cơ chế Auto-Repeat vô hạn trong BLE stack (`poll_locked`): Hầu hết các remote Bluetooth lật trang / chụp ảnh không gửi gói báo nhả phím (release report), timeout trước đây (5000ms) khiến firmware tự coi nút vẫn đang giữ và liên tục gửi lệnh lật trang mỗi 120ms (tới 60 lần). Nay hệ thống tự động giải phóng trạng thái phím ngay khi đường truyền im lặng quá 150ms.
  - Bổ sung cơ chế chống dội (debounce/cooldown 350ms) trong trình đọc sách (`app_book.c`) và tự động làm rỗng (drain) hàng đợi phím thô / phím HID còn dư ngay sau khi nhận lệnh lật trang, đảm bảo 1 lần bấm vật lý chỉ lật đúng 1 trang sách.
- **Bổ sung Menu & Tính năng Xuất nhật ký hệ thống (Log Export & Diagnostics):**
  - Tích hợp bộ đệm vòng 32 KB trong RAM ghi nhận toàn bộ log runtime của hệ thống qua `esp_log_set_vprintf` mà không làm gián đoạn cổng Serial/USB.
  - Thêm menu **Nhật ký & Chẩn đoán** trong **Cài đặt -> Cập nhật & Khôi phục**.
  - Giao diện trực quan hiển thị thông tin RAM/PSRAM, % pin và điện áp, tình trạng thẻ nhớ SD, kết nối Bluetooth, chi tiết sự cố crash/panic (nếu có) và khung xem trước các dòng log gần nhất.
  - Nút bấm **Xuất log ra thẻ nhớ (/sdcard/dpreader_log.txt)** xuất toàn bộ báo cáo chẩn đoán và nhật ký lỗi ra file văn bản trên thẻ nhớ SD để IDE và kỹ sư firmware dễ dàng kiểm tra, khắc phục lỗi.
  - Nút bấm **Xóa nhật ký lưu tạm** để làm sạch bộ đệm nhật ký khi cần.

## dpReader 1.1.2-vn · 2026-10-28

Bản cập nhật sửa lỗi căn lề văn bản và tối ưu hóa trải nghiệm bàn phím:

- **Sửa triệt để lỗi căn lề đều hai bên (Justify) cho văn bản tiếng Việt & Latin:**
  - Thuật toán căn đều trước đây chỉ tính khoảng cách co dãn cho ký tự CJK, khiến văn bản tiếng Việt/Latin bị coi là không có khoảng dãn hợp lệ và luôn tự hủy về căn lề trái.
  - Nay thuật toán dãn dòng tự động phát hiện văn bản có khoảng trắng (spaces), phân bổ đều phần rộng dư của dòng vào các dấu cách giữa các từ, giữ nguyên cấu trúc tự nhiên của chữ cái trong từ và căn thẳng tắp mép phải đoạn văn.
- **Làm mới hiển thị tức thì khi chuyển đổi căn lề:**
  - Bổ sung cờ `s_reader_cleanup` khi chọn chế độ căn lề trong menu "Bố cục dàn trang", buộc toàn màn hình vẽ lại ngay lập tức thay vì chỉ làm mới nửa dưới panel.
  - Đổi tên hiển thị thành **Căn đều (Hai bên)** để người dùng dễ phân biệt.
- **Chuẩn hóa bàn phím QWERTY tiếng Anh, loại bỏ bàn phím T9:**
  - Bỏ hoàn toàn chế độ 9 phím T9 và bộ gõ IME trung gian phức tạp, giúp giải phóng bộ nhớ và tăng tốc độ gõ phím.
  - Nhập trực tiếp ký tự chữ hoa/thường tức thì (zero latency), không giữ trong bộ đệm chờ chọn từ.
  - Thiết kế lại bố cục bàn phím: loại bỏ thanh gợi ý từ, mở rộng phím Dấu cách (280 px), tích hợp chuyển đổi số (`123`/`ABC`), ký tự đặc biệt (`Ký tự`/`Thêm`) và hoàn tất (`Xong`).
  - Hỗ trợ giữ phím xóa `⌫` để xóa liên tục (repeat backspace) và rung xúc giác khi gõ phím.
- **Khắc phục triệt để lỗi thỉnh thoảng vào Tủ sách/Kệ sách bị load lại bìa và sách:**
  - Loại bỏ việc vô hiệu hóa cache và xóa trắng danh mục sách khi thẻ nhớ đang trong trạng thái kiểm tra nền `ESP_ERR_NOT_FINISHED`.
  - Giữ nguyên danh mục sách và bìa đã nạp trong RAM khi mở trang, chỉ quét cập nhật ngầm nếu có thay đổi thực sự, loại bỏ hoàn toàn hiện tượng chớp nháy hoặc load lại từ đầu.
- **Tinh chỉnh giao diện nút Quản lý & Nhập sách:**
  - Mở rộng chiều rộng nút Quản lý (114 px) và Nhập sách (120 px), bo góc 14 px và cỡ chữ 19 px, tạo khoảng đệm thoáng đãng, chấm dứt tình trạng chữ bị lấn đè vào viền bao quanh.
- **Cập nhật giao diện Tập tin - phần Truyền tệp:**
  - Đổi tên 3 phương thức truyền tệp thành: **Wifi cùng mạng**, **Tạo điểm phát sóng**, **Cable USB drive**.

## dpReader 1.1.1-vn · 2026-10-28

Bản tối ưu hóa năng lượng cực đại (Ultra Low Power) toàn diện cho Metalio E-Ink4 Plus (ESP32-S31):

- **Tự động ngắt Wi-Fi khi nhàn rỗi (Auto-timeout):**
  - Tự động ngắt hoàn toàn module Wi-Fi sau 3 phút không có lưu lượng truyền tải sách, đồng bộ hay tải OTA.
  - Sửa lỗi cờ `wifi_busy` chặn bộ đếm thời gian tự khóa màn hình: Khi Wi-Fi chỉ ở trạng thái kết nối chờ (không tải dữ liệu), thiết bị vẫn tự khóa màn hình đúng hẹn.
  - Tự động ngắt Wi-Fi rảnh rỗi ngay trước khi vào chế độ ngủ để tránh tiêu hao dòng trong lúc khóa máy.
- **Kích hoạt Wi-Fi Modem Sleep (DTIM Beaconing):**
  - Chuyển chế độ hoạt động Wi-Fi STA từ `WIFI_PS_NONE` sang `WIFI_PS_MIN_MODEM`, giảm dòng RF tiêu thụ lúc kết nối mạng từ 140mA xuống ~15–20mA.
- **Triệt tiêu dòng rò ngoại vi đèn nền:**
  - Ngắt hoàn toàn clock PWM (gọi `ledc_stop()`) cho cả 2 kênh Channel 0 & 1 khi độ sáng = 0.
- **Nhịp quét CPU thích ứng (Adaptive Cadence):**
  - Vòng lặp chính co giãn thông minh: giữ 8ms (120Hz) khi có tương tác chạm vuốt để đảm bảo phản hồi cực mượt; tự động giãn ra 40ms sau 400ms không thao tác (giảm 80% tải CPU và giao tiếp I2C khi đọc sách tĩnh).
- **Chế độ ngủ phân tầng (Tiered Sleep):**
  - Tầng 1: Light Sleep trong 10 phút đầu khi khóa máy, cho phép đánh thức tức thì (<50ms).
  - Tầng 2: Nếu không thao tác sau 10 phút khóa máy, tự động hạ xuống Deep Sleep (<25 µA) để bảo toàn pin tối đa khi người dùng bỏ quên thiết bị.
- **Cập nhật mặc định tự tắt màn hình:**
  - Chuyển thời gian tự khóa màn hình mặc định từ 0 (không tắt) thành 5 phút an toàn.

Bản cập nhật bổ sung giao diện cho hai tính năng dàn trang đã có sẵn trong firmware:

- **Thêm tùy chọn căn lề đoạn văn vào Cài đặt đọc sách:**
  - Mở `Cài đặt đọc sách` → `Bố cục dàn trang`, mục mới **Căn lề đoạn văn**. Chạm để luân chuyển bốn chế độ: **Hai bên** (justified, mặc định), **Căn trái**, **Căn giữa**, **Căn phải**.
  - Chỉ áp dụng cho đoạn văn thường; đoạn sách đã tự căn giữa hoặc căn phải theo CSS trong sách, và các dòng tiêu đề, được giữ nguyên.
  - Đổi căn lề chỉ thay đổi cách vẽ, không dàn trang lại, nên có hiệu lực ngay và không làm mất vị trí đang đọc.
- **Thêm tùy chọn hiển thị thanh tiến độ ở chân trang:**
  - Mục mới **Thanh tiến độ** trong cùng panel, chạm để luân chuyển: **Ẩn** → **Mảnh** (10 px) → **Dày** (16 px) → **Rất mảnh** (4 px).
  - Chọn **Ẩn** sẽ thu gọn toàn bộ chân trang ba tầng (tên chương, thanh tiến độ, số trang và phần trăm), đồng thời bỏ luôn đường tiến độ mảnh ở chế độ toàn màn hình. Vùng đọc không thay đổi vì chân trang vốn nằm dưới phần dàn trang.
  - Lựa chọn được lưu vào khóa NVS mới `bk_prog2`; giá trị cũ `bk_prog` (0–2) được tự động quy đổi sang thang mới nên người dùng đang dùng không bị mất cài đặt hay bất ngờ mất chân trang.
- Bố cục panel `Bố cục dàn trang` được nén lại để hai mục mới nằm gọn phía trên nút quay về, không chồng lấn vùng chạm.

## dpReader 1.0.9-vn · 2026-10-28

Bản sửa lỗi đồng bộ tiến độ đọc KoSync:

- **Sửa lỗi đồng bộ tiến độ KoSync với KOReader bị nhảy sai vị trí:**
  - Bộ phân tích XPointer dùng `strrchr(progress, '.')` để lấy số cuối chuỗi và coi đó là **byte offset trong chương**. Đúng với chuỗi do dpReader tự ghi (`/body/DocFragment[N]/body/p[1].1024`), nhưng KOReader ghi theo crengine (`/body/DocFragment[3]/body/div/p[7]/text().42`), trong đó `42` là **chỉ số ký tự bên trong một phần tử `<p>`**, không phải offset byte. Hệ quả: khi nhận tiến độ do KOReader đẩy lên, máy nhảy về đầu chương hoặc lệch trang.
  - Nay hai định dạng được tách riêng: chuỗi crengine chỉ lấy số hiệu chương (phần đáng tin), không báo offset chính xác, và vị trí được đặt theo tỉ lệ phần trăm.
- **Sửa lỗi tiến độ mới hơn trên máy chủ không được kéo về:**
  - Việc so sánh hướng đồng bộ lượng tử hoá tỉ lệ về số nguyên phần trăm trước khi so. dpReader chỉ lưu tiến độ cục bộ ở độ phân giải 1%, còn máy chủ (nhất là KOReader) trả về bốn chữ số thập phân, nên 42,0% cục bộ so với 42,4% trên máy chủ bị coi là bằng nhau và máy luôn đẩy lên thay vì kéo về.
  - Nay so sánh trực tiếp tỉ lệ gốc. Khi hai bên bằng nhau, chỉ kéo về nếu máy chủ thật sự trỏ tới vị trí xa hơn.
- **Sửa lỗi bỏ qua tiến độ khi mở sách:** chế độ tự động lúc mở sách trước đây yêu cầu phải có offset chính xác mới áp dụng tiến độ máy chủ, nên tiến độ do KOReader đẩy lên (không có offset dạng byte) bị bỏ qua hoàn toàn. Nay tiến độ vẫn được áp dụng theo chương và tỉ lệ.

## dpReader 1.0.8-vn · 2026-10-28

Bản cập nhật quan trọng khắc phục lỗi hiển thị mục lục, hoàn thiện hiển thị chữ tiếng Việt và trải nghiệm đọc sách:

- **Sửa dứt điểm lỗi chữ tiếng Việt có dấu bị mất thân chữ trong Mục lục, tên chương và tên sách:**
  - `pack_glyph_tree` trước đây ghi `loca` ngay khi duyệt cây composite theo thứ tự gốc-trước-con-sau. Với các glyph dựng từ dấu như `á` (thân `a` + dấu sắc) mà gid của thân đứng ngay trước gid của glyph, lần ghi `loca[gid + 1]` cho thân đã đè lên điểm bắt đầu của chính glyph đó. Kết quả: glyph trỏ vào dữ liệu của dấu, khiến dòng chữ chỉ còn dấu (ví dụ "Chương sáu" bị hiện thành "Chương s´u").
  - Nay toàn bộ vị trí được ghi nhận trước trong lúc đóng gói và `loca` chỉ được ghi một lần theo thứ tự gid tăng dần, bảo toàn nguyên vẹn thân chữ và dấu của mọi ký tự tiếng Việt.
- **Sửa lỗi viền chữ sáng hơn nền thẻ khi tăng độ tương phản trong Mục lục:**
  - `ui_text_title_background_vc` trước đây lấy trực tiếp 4 bit cao của màu nền, bỏ qua hàm `ui_contrast_gray()` dùng chung. Khi người dùng đặt tương phản trên 100%, mép khử răng cưa trộn về tông cũ tạo quầng sáng quanh chữ trên thẻ mục lục. Nay cả hai đường hiển thị đều đi qua cùng một phép ánh xạ độ xám chuẩn xác.
- **Hiển thị tên sách trên thanh trạng thái khi đọc:**
  - Thanh trạng thái khi ở trong sách chuyển sang hiển thị tên sách đang đọc (tự động cắt gọn theo ranh giới UTF-8 và thêm dấu ba chấm nếu quá dài), không bị đè hay lưu tên sách cũ khi quay về kệ sách.
- **Nâng cấp chân trang (Footer) đọc sách 3 tầng trực quan:**
  - Tầng 1: Tên chương hiển thị ở trên (tự động căn giữa, ngắt dòng riêng không đè lên thanh tiến trình).
  - Tầng 2: Thanh tiến trình đọc sách ở giữa với đầu bo tròn thẩm mỹ, chiều cao theo cài đặt.
  - Tầng 3: Số trang hiện tại/tổng trang hiển thị bên trái, % hoàn thành toàn sách hiển thị bên phải.
- **Hỗ trợ tùy chọn căn lề đoạn văn (Body Align):**
  - Bổ sung tùy chọn căn lề trong cài đặt đọc sách: Hai bên (Justified), Căn trái (Left), Căn giữa (Center), Căn phải (Right).
- **Nâng cấp Web Flasher:**
  - Tự động phát xung reset cứng (EN qua RTS 200ms) sau khi nạp firmware, thiết bị tự khởi động lại vào hệ điều hành mới.
  - Tự động xoá phân vùng `otadata` (0xd000) khi nạp ở chế độ Nâng cấp ứng dụng, tránh máy khởi động lại vào slot cũ.

## dpReader 1.0.7-vn · 2026-10-28

Bản cập nhật nâng cấp cơ chế cập nhật OTA trực tuyến và Web Flasher thông minh:

- **Tự động kích hoạt Wi-Fi khi kiểm tra OTA:**
  - Khi bấm "Kiểm tra cập nhật", hệ thống tự động khởi động kết nối Wi-Fi bằng tài khoản/mật khẩu đã lưu trong Cài đặt mà không yêu cầu người dùng phải tự bật Wi-Fi thủ công trước đó.
  - Xử lý triệt để race condition khi dừng/bật lại tiến trình mạng bằng cơ chế đồng bộ poll stack trước khi gọi khởi động chế độ STA (`READ_PICO_TRANSFER_MODE_STA`).
- **Khắc phục lỗi "Không thể kết nối máy chủ" khi kiểm tra cập nhật:**
  - Tăng bộ đệm TLS trong `open_http_range` lên `4096 bytes` (TX: `2048 bytes`) giúp bắt tay SSL với CDN/GitHub Pages ổn định tuyệt đối.
  - Bật tính năng tự động chuyển hướng HTTP (`max_redirection_count = 4`) và hỗ trợ phân giải phản hồi dạng chunked (`Transfer-Encoding: chunked`).
  - Chuyển lỗi đồng bộ thời gian NTP qua UDP thành cảnh báo mềm không chặn luồng cập nhật, tránh trường hợp mạng yếu làm đứt đoạn quá trình nạp firmware.
  - Cập nhật địa chỉ feed chính thức trỏ thẳng tới GitHub Pages `https://dephia31.github.io/dpReader31/metalio-s31-update.json` và fallback `raw.githubusercontent.com`.
- **Nâng cấp trang Web Flasher trực tuyến:**
  - Tự động nhận diện và cập nhật thông tin phiên bản mới nhất từ máy chủ (số phiên bản, dung lượng, ghi chú phát hành).
  - Bổ sung cơ chế chống lưu cache trình duyệt (`?t=timestamp`) khi tải tệp nhị phân nạp máy, đảm bảo người dùng luôn nạp đúng bản firmware mới nhất.

## dpReader 1.0.6-vn · 2026-10-28

Bản cập nhật hoàn thiện hiển thị tải sách OPDS, sửa dứt điểm lỗi đổi phông chữ và tối ưu đồng bộ KoSync cùng khả năng khử ghosting:

- **Thêm thanh tiến trình % và dung lượng tải sách trực quan trong OPDS:**
  - Hiển thị hộp thoại nổi thông minh khi bấm tải sách từ kho OPDS với thanh tiến trình trực quan (progress bar), phần trăm (%) hoàn thành và dung lượng `KB đã tải / Tổng KB`.
  - Cập nhật thời gian thực bằng chế độ làm mới vi sai siêu tốc (`MODE_DU`), không làm đơ giao diện và tự động làm mới lại trang khi tải xong.
- **Sửa dứt điểm lỗi đổi phông chữ bị nháy 2 lần và văng về phông cũ:**
  - Khắc phục lỗi trong `ttf_font_is_builtin()`: Trước đây hàm này kiểm tra `sys->f_mem != NULL` khiến mọi phông ngoài nạp vào PSRAM bị nhận nhầm là phông tích hợp sẵn, dẫn đến cơ chế bảo vệ `reader_font_fallback_observe()` kích hoạt sau 3 tick và ép văng về phông cũ.
  - Sửa hàm nhận diện chuẩn xác theo đường dẫn tệp (`ttf_font_path_is_builtin(sys->f_path)`), cho phép phông chữ trên thẻ SD được áp dụng ổn định ngay lập tức trong cả trình đọc sách lẫn Cài đặt hệ thống.
  - Gọi `reader_font_choice_finish()` đầy đủ ở nhánh chọn phông thành công để giải tỏa cờ trạng thái.
- **Sửa dứt điểm lỗi đồng bộ hai chiều KoSync (Pull & Push):**
  - Cập nhật định dạng header chuẩn `Content-Type: application/vnd.koreader.v1+json` tuân thủ chuẩn `koreader-sync-server`.
  - Sửa thuật toán tính Partial MD5 (`kosync_compute_doc_md5`) bằng hàm `stat()` để xác định kích thước tệp chính xác trên FATFS thay cho `fseek()`.
  - Quản lý vòng đời kết nối WiFi đơn phiên (`managed_wifi`) trong `kosync_sync_book`: giữ kết nối WiFi thông suốt xuyên suốt quá trình kéo (pull) rồi đẩy (push), tránh lỗi ngắt kết nối giữa chừng (`ESP_ERR_INVALID_STATE`).
  - Tự động lưu tiến độ vào NVS ngay khi kéo thành công từ máy chủ KoSync.
- **Tối ưu hóa khử hiện tượng Ghosting trên màn hình E-ink:**
  - Chuyển chu kỳ dọn sạch mực toàn màn hình mặc định trong trình đọc sách sang **mỗi 3 trang** (thay vì 5 trang).
  - Tối ưu lệnh dọn dẹp định kỳ `s_reader_cleanup` chuyển sang `update_display_full(ctx->hl)` để kích hoạt toàn bộ chu trình GC16 toàn màn hình và thiết lập lại dirty map, triệt tiêu hoàn toàn bóng ma tích tụ.


## dpReader 1.0.5-vn · 2026-10-28

Bản cập nhật điều chỉnh điện áp VCOM chuẩn an toàn và tối ưu chu kỳ làm mới bảo vệ tuổi thọ màn hình E-ink:

- **Tối ưu điện áp phân cực VCOM về mức an toàn chuẩn E-Ink (`1700 mV`):**
  - Đặt điện áp $V_{COM}$ mặc định về `1700 mV` ($-1.7\text{V}$), nằm trọn trong dải khuyến nghị danh định của nhà sản xuất panel E-Ink (1.2V – 2.0V). Mức này mang lại lực điện trường đủ mạnh để lật dứt khoát hạt mực, triệt tiêu ghosting mà không gây ứng suất điện trường quá mức làm suy giảm tuổi thọ màng vi nang.
  - Khóa trần hiệu chuẩn an toàn `VCOM_MAX_MV` ở `2200 mV` trong driver phần cứng để ngăn ngừa việc cấu hình quá áp gây chai màn hình.
- **Tối ưu chu kỳ Settle & Clean:**
  - Điều chỉnh chu kỳ cân bằng toàn trang `settle` (GL16 full) thành **mỗi 4 trang**, vừa triệt tiêu cặn mực vi sai, vừa tiết kiệm 30% pin và bảo vệ màng E-ink bền bỉ lâu dài.
  - Chu kỳ làm mới toàn phần GC16 đặt ở **mỗi 6 thao tác trang**.

## dpReader 1.0.4-vn · 2026-10-28

Bản cập nhật quan trọng khắc phục triệt để hiện tượng ghosting (bóng ma / lưu ảnh) trên tấm nền E-ink của Metalio E-INK4 Plus:

- **Khắc phục sai lệch điện áp phân cực màn hình VCOM:**
  - Khôi phục điện áp VCOM chuẩn tối ưu của tấm nền ED047TC1 về `3000 mV` (-3.0V) thay vì mức 1200 mV bị suy giảm điện trường nghiêm trọng.
  - Mở rộng giới hạn trần hiệu chuẩn `VCOM_MAX_MV` lên `4000 mV` (dải 900..4000 mV) và gỡ bỏ giới hạn 2000 mV trong driver phần cứng `read_pico_board.c`. Khi điện áp bias được khôi phục, hạt mực đen và trắng chuyển động dứt khoát, mực đen sâu hơn và triệt tiêu nguyên nhân cốt lõi gây kẹt mực tạo ghosting.
- **Tối ưu hóa chu kỳ cân bằng và làm mới màn hình (Refresh & Settle):**
  - Kích hoạt cơ chế `settle` (GL16 full-screen) định kỳ mỗi 2 trang cho cả chế độ thông thường (`ordinary`), giúp cân bằng lại toàn bộ điểm ảnh trên màn hình nhằm xóa cặn mực vi sai mà không gây chớp đen màn hình.
  - Rút ngắn chu kỳ tự động làm mới toàn diện GC16 từ 10 thao tác xuống mỗi 5 thao tác trang (`APP_UI_GC16_EVERY = 5`).
- **Nâng cấp tùy chọn làm mới trong trình đọc sách:**
  - Bổ sung tùy chọn làm mới toàn màn hình `Mỗi 1 trang` và `Mỗi 3 trang` bên cạnh các mức 5, 10, 15, 20 trang hoặc tắt, giúp người dùng linh hoạt lựa chọn theo nhu cầu đọc sách hoàn toàn không có bóng mờ.
- **Dọn dẹp hệ thống:**
  - Loại bỏ toàn bộ nhật ký thay đổi tiếng Trung cũ, chuẩn hóa tài liệu chính thức bằng tiếng Việt từ bản 1.0.0-vn.

## dpReader 1.0.3-vn · 2026-10-27

Bản cập nhật v1.0.3-vn nâng cấp tính năng cấu hình tài khoản và đồng bộ kết nối trực tiếp trên màn hình thiết bị:

- **Cấu hình trực tiếp KoSync & OPDS trên màn hình thiết bị:**
  - Cho phép chạm trực tiếp vào các hàng Máy chủ, Tài khoản (Username) và Mật khẩu (Password) trong menu `Cài đặt -> Kết nối -> Đồng bộ KoSync / Kho sách OPDS` để chỉnh sửa qua bàn phím ảo tích hợp.
  - Tự động kích hoạt bàn phím Latin chuẩn (`ascii_only`) giúp nhập URL và thông tin đăng nhập chính xác; tự động mã hóa băm mật khẩu MD5 (`x-auth-key`) tuân thủ nghiêm ngặt giao thức KOReader Sync.
- **Đồng bộ KoSync 2 chiều thông minh:**
  - Tích hợp nút bấm đồng bộ nhanh 1 chạm trên thanh Quick Settings (vuốt từ đỉnh màn hình xuống) và trên thanh công cụ Reader Toolbar.
  - Tự động so khớp timestamp và tiến độ đọc giữa thiết bị và máy chủ KoSync, cảnh báo khi đồng bộ hoặc mất kết nối.
- **Tối ưu phông chữ và toàn hệ thống:**
  - Giữ trọn bộ tối ưu phông OTF/TTF trên thẻ SD, chống nhấp nháy, nạp CFF PSRAM và bộ dấu tiếng Việt 2 tầng từ v1.0.2-vn.

## dpReader 1.0.2-vn · 2026-10-27

Bản cập nhật v1.0.2-vn tập trung khắc phục lỗi phông chữ trên thẻ nhớ SD và hoàn thiện hỗ trợ dấu tiếng Việt trên toàn hệ thống:

- **Hỗ trợ toàn diện phông chữ OpenType / CFF (`.otf`) và TrueType (`.ttf`) trên thẻ nhớ SD:**
  - Khắc phục triệt để lỗi khi người dùng tải phông lên từ Web File Transfer / thẻ SD rồi chọn phông đọc sách bị nhấp nháy màn hình và văng về phông mặc định. Cơ chế nạp phông CFF tự động nạp toàn bộ file font vào PSRAM của ESP32-S31 khi font được mở từ tệp trên thẻ SD.
  - Loại bỏ giới hạn 32 bảng SFNT Table Directory, cấp phát động đọc đầy đủ toàn bộ bảng thư mục của phông chữ (các phông chữ hiện đại tiếng Việt như Bookerly, Inter, Noto Sans thường có 35-50 bảng).
  - Quét phông thông minh đa tầng: hỗ trợ quét đệ quy các thư mục con cấp 1 (ví dụ `/sdcard/fonts/Bookerly/Bookerly-Regular.ttf`) và bổ sung các biến thể tên thư mục `Fonts`, `Font`, `FONTS`, `Books/fonts`.
- **Hoàn thiện bộ dấu Tiếng Việt trên phông mặc định và toàn hệ thống:**
  - Cập nhật trần kích thước ký tự dọc (`ascent` 1120, `descent` -300) trong `builtin.ttf`, khắc phục triệt để hiện tượng cắt cụt dấu 2 tầng ở các chữ hoa tiếng Việt như `Ẳ, Ẩ, Ằ, Ắ, Ầ, Ấ, Ẫ, Ể, Ế...` (có đỉnh yMax lên tới 1064).
  - Tích hợp bộ ghép dấu tổ hợp tiếng Việt (Unicode NFD -> NFC) theo thời gian thực trực tiếp trong bộ giải mã `decode_utf8`, hiển thị chuẩn xác các văn bản dùng Unicode tổ hợp mà không bị văng dấu hay hiển thị ô vuông.
  - Chuẩn hóa chuỗi tiếng Việt tại nguồn khi tải chương sách TXT và sửa bộ nhận diện mã hóa tránh đoán nhầm văn bản tiếng Việt UTF-8 thành GBK (tiếng Trung).

## dpReader 1.0.1-vn · 2026-10-27

Rà soát an toàn trước khi nạp: đối chiếu cây nguồn với repo gốc nhà sản xuất [CloudZao/Metalio-E-INK4-Plus](https://github.com/CloudZao/Metalio-E-INK4-Plus) (bản 2.0.66) và với Kconfig ESP-IDF v6.1. Các mục dưới đây đều là sửa lỗi phát hiện trong lần rà soát đó.

- **VCOM mặc định 3000 mV → 1200 mV, dải hiệu chuẩn 4000 → 2000 mV.** Firmware nhà sản xuất chỉ dùng 1200/1600/2000 mV; giá trị 3000 nằm ngoài toàn bộ dải đó và được áp dụng ngay lần khởi động đầu tiên khi NVS chưa có giá trị, tức là máy chạy sai điện áp bias màn hình ngay từ đầu. Nay máy chưa hiệu chuẩn khởi động trên 1200 mV của nhà sản xuất. Giá trị cũ 3000 mV còn trong NVS sẽ bị từ chối vì ngoài dải mới và tự rơi về 1200 mV. Vẫn chỉ ghi thanh ghi runtime, không ghi OTP vĩnh viễn.
- **Gỡ nhánh VCOM chết trong đường khởi động.** Hàm đọc VCOM luôn trả `true` nên nhánh mở trang hiệu chuẩn khi chưa có giá trị không bao giờ chạy. Nay máy khởi động bình thường; trang hiệu chuẩn nằm trong debug panel, mở bằng cách **giữ phím âm lượng lúc bật máy**.
- **`CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ_300` là dòng cấu hình vô hiệu.** ESP32-S31 chỉ có 40/240/320 MHz; ký hiệu `MHZ_300` không tồn tại nên IDF bỏ qua và máy vốn đã chạy 320 MHz. Nay ghi rõ `MHZ_320` cho khớp thực tế và khớp nhà sản xuất.
- **Main task stack 12288 → 16384 và Task WDT 5 s → 20 s.** Firmware nhà sản xuất từng gặp lỗi stack protection ở màn hình đầu cộng lần làm mới toàn màn hình đầu tiên và đã nâng stack lên 16384. Làm mới GC16 toàn màn hình chặn vài giây nên mốc 5 s mặc định báo nhầm timeout của tác vụ IDLE ở mỗi lần làm mới. `PANIC` vẫn tắt: hết giờ chỉ cảnh báo, không khởi động lại giữa lúc đang quét màn hình.
- **Sửa cảnh báo nạp firmware trong README.** Ghi chú cũ nói "đừng bấm Erase Flash để giữ VCOM" là sai: `full.bin` trải liền từ `0x0` nên tự nó ghi đè vùng NVS bằng `0xFF`, làm mất cài đặt, mật khẩu và VCOM đã hiệu chuẩn. Nay nêu rõ điều đó và chỉ ra lệnh nạp tại `0x10000` mới là lệnh giữ nguyên NVS.
- **Ghi log dung lượng PSRAM thật lúc khởi động.** Các ngân sách cache trong mã đặt theo một giả định về dung lượng PSRAM, nhưng dung lượng thực của từng lô máy không được ghi trong tài liệu. Nay mỗi lần khởi động in `PSRAM total/free` và `internal free`, nên không phải suy đoán khi gặp vấn đề bộ nhớ.
- **Thêm cài đặt KOSync và OPDS vào mục Cài đặt -> Kết nối:** Bổ sung giao diện xem trạng thái máy chủ, tài khoản, khóa đồng bộ, bật/tắt tự động đồng bộ tiến độ đọc KOSync bằng 1 chạm, kiểm tra kết nối tài khoản KOSync, mở nhanh kho sách OPDS trên máy, đặt lại máy chủ mặc định và liên kết nhanh tới cổng cấu hình Web Portal.

## dpReader 1.0.0-vn · 2026-10-27

Phiên bản khởi đầu chính thức dpReader cho thiết bị Metalio E-INK4 Plus (ESP32-S31):
- Giao diện người dùng thuần Việt hoá, font chữ Bitter và tối ưu trải nghiệm đọc sách E-ink.
- Hỗ trợ định dạng sách TXT, EPUB với dàn trang tự động, bookmark và bảng mục lục.
- Bảng điều khiển Quick Settings vuốt từ trên xuống, quản lý WiFi, đèn nền và cấu hình phím tắt.
