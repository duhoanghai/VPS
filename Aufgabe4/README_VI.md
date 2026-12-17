# Giải thích Aufgabe 4 bằng tiếng Việt

## 1. Bài này khác bài 2 và 3 ở đâu?

- Aufgabe 2: tự gửi/nhận dữ liệu với UDP hoặc TCP.
- Aufgabe 3: dùng MPI để trao đổi dữ liệu.
- Aufgabe 4: dùng **TACO**, một Middleware. Không cần tự gọi
  MPI_Send/MPI_Recv; dùng Remote Method Invocation (RMI).

Theo Übung 5, **Server (Node 0)** giữ toàn bộ Board, còn Client
là các distributed objects trên worker nodes. Không được dùng
Object Groups cho Aufgabe 4.

## 2. Đọc code theo thứ tự này

1. src/main.cc: gọi taco::init; chỉ Node 0 tiếp tục chạy main.
2. src/taco_life/Coordinator.cc: chia việc, tạo Board, tạo Client,
   chạy từng thế hệ, chờ Future, ghi RLE.
3. src/taco_life/TacoClient.cc: mỗi Client truy cập Board bằng RMI.
4. src/simulation/Slice.cc và include/simulation/Slice.h:
   tính các ô thuộc phần Board được giao.
5. src/simulation/SharedBoard.cc: Board cũ + Board mới, đọc/ghi
   nhóm 64 ô, đổi hai Buffer khi tất cả Client đã hoàn thành.
6. LocalBoard, Life và Rle: các thành phần Game of Life từ bài trước.

Tại sao hai Buffer? Nếu Client A ghi thay đổi vào Board đang đọc,
Client B sẽ đọc nhầm dữ liệu thế hệ mới, kết quả sai. Vì vậy tất cả Client
chỉ đọc Buffer current và ghi vào Buffer next. Server chờ tất cả Future
rồi mới đổi current/next.

## 3. Các lệnh chạy

Trên Mac có thể kiểm tra phần logic mà không cần TACO:

```bash
make test
./bin/gol_local --input boards/glider.rle --steps 10 --output local.rle
```

Trên Hive (TACO được cài ở /opt/taco/include):

```bash
make
mpirun -np 3 ./bin/gol_taco --input boards/glider.rle --clients 2 \
  --steps 10 --output taco.rle --verbose
```

- -np 3: 3 tiến trình TACO, 1 Server và 2 worker.
- --clients 2: 2 đối tượng Client; có thể nhiều Client cùng một tiến trình.
- --ranks 1,2,1,2: đặt bốn Client trên hai worker.
- --steps 10: chạy 10 thế hệ.
- --input: file Board đầu vào.
- --output: lưu Board cuối vào file RLE.
- --verbose: in mỗi bước; tắt tùy chọn này khi benchmark.

## 4. Để hoàn thành phần Performancevergleich

Chạy `make test-taco` trên Hive, sau đó xem mục 7 trong README tiếng Đức.
Thay đường dẫn Board chính thức và hostfile theo yêu cầu của trường.
Đo các kích thước, số Client, số Node và cách phân bố khác nhau.
So sánh thời gian thật với UDP, TCP, MPI của Aufgabe trước cùng điều kiện.
Đính kèm bảng và phân tích thật khi nộp.

**Lưu ý:** bản local chỉ kiểm tra logic. TACO thật cần Hive; không thể
suy ra thời gian Hive từ việc chạy local. Các giá trị benchmark chưa
được điền vì phải đo thực tế.
