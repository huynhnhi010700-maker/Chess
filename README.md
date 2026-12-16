# Cờ Tướng OOP / Xiangqi OOP

> [Tiếng Việt](#tiếng-việt) | [English](#english)

---

## Tiếng Việt

### 1. Giới thiệu

**Cờ Tướng OOP** là dự án trò chơi Cờ Tướng được xây dựng bằng **C++17** theo phương pháp lập trình hướng đối tượng. Dự án sử dụng **SFML 2.6.1** để tạo cửa sổ, hiển thị bàn cờ và quân cờ, xử lý tương tác bàn phím/chuột, hoạt ảnh di chuyển mượt mà, cùng nhạc nền và hiệu ứng âm thanh.

Mã nguồn được tổ chức rõ ràng thành các thành phần: quản lý trạng thái và luật chơi, bộ máy đánh với người dùng, giao diện đồ họa, các lớp quân cờ và bộ kiểm thử đơn vị.

### 2. Tính năng chính

- **Nhiều chế độ chơi:**
  - **Đấu với máy (PvE)** với 3 mức độ khó (*Dễ*, *Vừa*, *Khó*).
  - **2 người chơi (PvP)** trên cùng một thiết bị.
  - **Cờ thế (Endgame Puzzles)** gồm 5 thế cờ kinh điển có giới hạn số nước chiếu bí và tự động lưu tiến độ các thế đã giải.
- **Bảng hướng dẫn trước khi chơi:** Tự động hiển thị tóm tắt chế độ/thế cờ, luật chơi và phím tắt trước khi đồng hồ bắt đầu đếm; người chơi bấm **Bắt đầu chơi / Bắt đầu giải** để vào trận.
- **Luật Cờ Tướng chuẩn:** Tướng và Sĩ đi trong cung; Tượng đi chéo 2 ô, không qua sông và bị chặn mắt Tượng; Mã đi chữ L và bị cản chân; Xe đi ngang/dọc không xuyên quân; Pháo ăn quân qua đúng 1 quân làm ngòi; Tốt tiến 1 ô và được đi ngang sau khi qua sông.
- **An toàn cho Tướng & Xử hòa:** Ngăn nước đi tự đưa Tướng vào thế bị chiếu hoặc để hai Tướng lộ mặt trực diện. Xử hòa khi lặp thế 3 lần hoặc cả hai bên không còn đủ lực chiếu bí.
- **Hỗ trợ trực quan trên bàn cờ:**
  - Tọa độ cột `1–9` dọc hai mép bàn cờ (tự cập nhật khi lật bàn).
  - Phân biệt rõ ô đi hợp lệ (chấm xanh lá) và ô có thể ăn quân (vòng đỏ/cam nổi bật).
  - Đánh dấu nước đi gần nhất, cảnh báo chiếu tướng và hoạt ảnh lướt quân.
  - Con trỏ chuột tự động chuyển sang hình bàn tay khi rê qua nút bấm hoặc quân cờ hợp lệ.
- **Đồng hồ theo lượt & Thanh tiến độ:** Mỗi lượt có `02:00` (120 giây) kèm thanh thời gian đổi màu (xanh → vàng → đỏ) và cảnh báo nhấp nháy khi còn ≤ 15 giây; hết giờ sẽ bị xử thua.
- **Lịch sử nước đi có thể cuộn:** Ghi biên bản theo ký hiệu Hán–Việt (`B7.1`, `P2-5`, `M7/3`…), hỗ trợ cuộn bằng con lăn chuột hoặc nút lên/xuống kèm thanh cuộn.
- **Lưu và tải ván:** Nhấn **F5** hoặc nút **Lưu ván** để lưu tiến độ ván đang chơi (có hộp thoại nhắc lưu khi thoát nếu có thay đổi chưa lưu).
- **Âm thanh và cài đặt:** Tùy chỉnh mức âm lượng theo nấc (`0% – 100%`) riêng cho âm thanh và nhạc nền, chuyển đổi song ngữ **Tiếng Việt / English**, và chọn 2 hình nền.

### 3. Cấu trúc thư mục

```text
.
├── assets/       # Bàn cờ, quân cờ, phông chữ, hình nền và âm thanh
├── saves/        # Ván đã lưu (saves/manual/) và cài đặt người dùng
├── src/
│   ├── ai/       # Bộ máy lựa chọn nước đi khi đấu với máy
│   ├── core/     # Bàn cờ, nước đi, luật và trạng thái ván đấu
│   ├── pieces/   # Lớp cơ sở QuanCo và các lớp quân cờ cụ thể
│   ├── ui/       # Giao diện SFML và xử lý tương tác
│   └── main.cpp  # Điểm khởi chạy chương trình
├── tests/        # Bộ kiểm thử đơn vị (board, pieces, game, AI)
└── CMakeLists.txt
```

### 4. Cài đặt và biên dịch trên Visual Studio 2022

#### Yêu cầu
- Windows 10/11.
- Visual Studio 2022 với workload **Desktop development with C++** và thành phần **CMake**.
- Kết nối Internet trong lần cấu hình đầu để CMake tự tải SFML 2.6.1 bằng `FetchContent`.

#### Mở và chạy dự án
1. Mở Visual Studio 2022, chọn **File → Open → Folder...** và chọn thư mục gốc chứa `CMakeLists.txt`.
2. Chờ Visual Studio cấu hình CMake và tải SFML (lần đầu).
3. Chọn cấu hình **x64-Release** (hoặc **x64-Debug**) và target **XiangqiOOP.exe**.
4. Chọn **Build → Build All** để biên dịch, sau đó nhấn **Ctrl+F5** để chạy.

#### Biên dịch bằng dòng lệnh
```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```
Tệp thực thi được tạo tại `build/Release/XiangqiOOP.exe`.

### 5. Điều khiển

- **Chuột:** Chọn quân, chọn ô đích, cuộn lịch sử nước đi bằng con lăn chuột.
- **W, A, S, D** hoặc **phím mũi tên:** Di chuyển con trỏ trên bàn cờ.
- **Enter / Space:** Chọn quân, xác nhận ô đích hoặc bắt đầu ngay từ bảng hướng dẫn.
- **R:** Lật bàn cờ.
- **F5:** Lưu nhanh ván đang chơi.
- **H:** Mở bảng hướng dẫn luật di chuyển quân cờ.
- **Esc:** Về menu (hoặc quay lại màn hình trước).

---

## English

### 1. Overview

**Xiangqi OOP** is a Chinese Chess (Xiangqi) desktop game developed in **C++17** using Object-Oriented Programming principles. It uses **SFML 2.6.1** for rendering the board and pieces, handling mouse and keyboard input, smooth piece movement animations, background music, and sound effects.

The codebase is cleanly separated into core game rules and board state, AI opponent, graphical user interface, individual piece classes, and unit tests for maintainability and extensibility.

### 2. Key Features

- **Multiple Game Modes:**
  - **VS Bot (PvE)** with 3 difficulty levels (*Easy*, *Medium*, *Hard*).
  - **2 Players (PvP)** on the same device.
  - **Endgame Puzzles** featuring 5 classic mate-in-N puzzles with persistent completion tracking.
- **Pre-Game Briefing Modal:** Displays mode/puzzle summary, rules, and shortcuts before starting a match or puzzle; the turn timer stays paused until the player clicks **Start Playing / Start Puzzle**.
- **Complete Xiangqi Rules:** General and Advisor restricted to the palace; Elephant moves two points diagonally without crossing the river and can be blocked at the eye; Horse moves in an L-shape and can be hobble-blocked; Rook moves orthogonally; Cannon captures by jumping over exactly one screen piece; Soldier advances and gains sideways movement after crossing the river.
- **General Safety & Draw Rules:** Prevents self-check and flying-general (facing generals) moves. Declares a draw on threefold repetition or when neither side has sufficient mating material.
- **Visual Board Aids:**
  - File coordinates (`1–9`) along both board edges that automatically adapt when flipping the board.
  - Clear visual distinction between legal empty destinations (green dots) and capturable opponent pieces (red/orange rings).
  - Last-move highlights, pulsing check warning, smooth eased move animation, and hand cursor feedback on interactive elements.
- **Turn Timer & Progress Bar:** `02:00` (120 seconds) per turn with a color-coded progress bar (green → amber → red) and pulsing low-time warning under 15 seconds; running out of time loses the match.
- **Scrollable Move History:** Records moves in traditional notation (`B7.1`, `P2-5`, `M7/3`, etc.) with mouse wheel scrolling, up/down buttons, and a scrollbar.
- **Manual Save & Load:** Press **F5** or click **Save Game** to create a resumable checkpoint in `saves/manual/`, with an unsaved-progress confirmation modal when leaving an active match.
- **Audio & Settings:** Step-based volume controls (`0% – 100%`) independently for sound effects and background music, instant **Vietnamese / English** language switching, and selectable board backgrounds.

### 3. Project Structure

```text
.
├── assets/       # Board, piece sprites, fonts, backgrounds, and audio
├── saves/        # Saved games (saves/manual/) and user settings
├── src/
│   ├── ai/       # Computer player move evaluation and search
│   ├── core/     # Board state, moves, rules, and match management
│   ├── pieces/   # Abstract QuanCo base class and concrete piece classes
│   ├── ui/       # SFML application window, screens, and rendering
│   └── main.cpp  # Program entry point
├── tests/        # Unit tests (board, pieces, game logic, AI)
└── CMakeLists.txt
```

Each piece type inherits from the abstract base class `QuanCo` to generate its own moves. `Board` manages piece placement and move validation, while `Game` coordinates turns, timers, draw conditions, and move history.

### 4. Building & Running (Visual Studio 2022)

#### Prerequisites
- Windows 10/11.
- Visual Studio 2022 with the **Desktop development with C++** workload and **CMake** tools.
- Internet connection on the first configure step so CMake can fetch SFML 2.6.1 via `FetchContent`.

#### Open & Run in Visual Studio
1. Open Visual Studio 2022, select **File → Open → Folder...**, and choose the repository root containing `CMakeLists.txt`.
2. Wait for CMake configuration and SFML download (first time only).
3. Select **x64-Release** (or **x64-Debug**) and set the startup target to **XiangqiOOP.exe**.
4. Choose **Build → Build All**, then press **Ctrl+F5** to launch.

#### Command-Line Build
```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```
The compiled executable is placed at `build/Release/XiangqiOOP.exe`, with `assets/` automatically copied next to the binary.

### 5. Controls

- **Mouse:** Click to select/move pieces; use the scroll wheel over Move History to browse earlier turns.
- **W, A, S, D** or **Arrow Keys:** Move the board cursor.
- **Enter / Space:** Select a piece, confirm a move, or start from the pre-game briefing modal.
- **R:** Flip the board perspective.
- **F5:** Quick-save the current match.
- **H:** Open piece movement rules.
- **Esc:** Return to menu or previous screen.

Manual saves are stored in `saves/manual/`, and UI/audio/puzzle preferences are saved in `saves/settings.txt`.
