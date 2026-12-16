# Cờ Tướng OOP / Xiangqi OOP

> [Tiếng Việt](#tiếng-việt) | [English](#english)

---

## Tiếng Việt

### 1. Giới thiệu

**Cờ Tướng OOP** là đồ án trò chơi Cờ Tướng được xây dựng bằng **C++17** theo phương pháp lập trình hướng đối tượng, sử dụng **SFML 2.6.1** để hiển thị đồ họa, xử lý thao tác chuột/bàn phím, hoạt ảnh di chuyển quân cờ, nhạc nền và hiệu ứng âm thanh.

- **Trường:** Đại học Khoa học Tự nhiên, ĐHQG-HCM — Khoa Khoa học Liên Ngành
- **Môn học:** Phương pháp lập trình hướng đối tượng 2
- **Giáo viên hướng dẫn:** TS. Trương Toàn Thịnh

### 2. Tính năng chính

- **Nhiều chế độ chơi:**
  - **Đấu máy (PvE)** với 3 mức độ khó (*Dễ*, *Vừa*, *Khó*).
  - **2 người chơi (PvP)** trên cùng một thiết bị.
  - **Cờ thế (Endgame Puzzles)** gồm 5 thế cờ kinh điển (*Song Xa Đoạt Soái*, *Mã Hậu Pháo*, *Thiết Môn Thuyên*, *Thiên Địa Pháo*, *Pháo Mã Tranh Hùng*) có giới hạn số nước chiếu bí và tự động lưu trạng thái các thế đã giải.
- **Bảng hướng dẫn trước khi chơi:** Tự động hiện tóm tắt chế độ/thế cờ, luật chơi và phím tắt trước khi đồng hồ chạy; người chơi bấm **Bắt đầu chơi / Bắt đầu giải** để vào trận.
- **Luật Cờ Tướng chuẩn:** Đầy đủ luật di chuyển của 7 loại quân (Tướng, Sĩ, Tượng, Mã, Xe, Pháo, Tốt), kiểm tra an toàn cho Tướng (chống tự chiếu, chống lộ mặt Tướng) và xử hòa (lặp thế 3 lần hoặc thiếu lực chiếu bí).
- **Trực quan trên bàn cờ:**
  - Tọa độ cột `1–9` quanh hai mép bàn cờ (tự cập nhật khi lật bàn).
  - Phân biệt rõ ô đi hợp lệ (chấm xanh lá) và ô có thể ăn quân (vòng đỏ/cam bao ngoài quân địch).
  - Đánh dấu nước đi gần nhất, cảnh báo chiếu tướng nhấp nháy, hoạt ảnh lướt quân và con trỏ chuột hình bàn tay khi rê qua vùng tương tác.
- **Đồng hồ theo lượt & Thanh tiến độ:** Mỗi lượt có `02:00` (120 giây) kèm thanh thời gian đổi màu (xanh → vàng → đỏ) và cảnh báo nhấp nháy khi còn ≤ 15 giây; hết giờ sẽ bị xử thua.
- **Lịch sử nước đi có thể cuộn:** Ký hiệu biên bản Hán–Việt (`B7.1`, `P2-5`, `M7/3`…), hỗ trợ cuộn bằng con lăn chuột hoặc nút lên/xuống kèm thanh cuộn.
- **Lưu và tải ván:** Nhấn **F5** hoặc nút **Lưu ván** để tạo bản lưu trong `saves/manual/`; có hộp thoại nhắc lưu khi thoát ván chưa lưu.
- **Âm thanh & Cài đặt:** Chỉnh mức âm lượng theo nấc (`0% – 100%`) riêng cho âm thanh và nhạc nền, chuyển đổi song ngữ **Tiếng Việt / English**, và chọn 2 hình nền bàn cờ.

### 3. Cấu trúc thư mục

```text
Chess/
├── assets/
│   ├── font/
│   │   ├── dearpix-2-01.otf       # Phông chữ chính hỗ trợ tiếng Việt
│   │   └── VT323-Regular.ttf      # Phông chữ dự phòng
│   ├── board.png                  # Hình bàn cờ tướng
│   ├── manhinhchinh1.png          # Hình nền màn hình khởi động
│   ├── nentron_banco.png          # Hình nền bàn cờ 1
│   ├── nentron_banco2.png         # Hình nền bàn cờ 2
│   ├── nut_menu.png, nut_ready.png
│   ├── red_*.png, black_*.png     # 14 sprite quân cờ Đỏ và Đen
│   ├── ambient.wav                # Nhạc nền
│   ├── move.wav                   # Âm thanh đi quân
│   └── capture.wav                # Âm thanh ăn quân
├── src/
│   ├── ai/
│   │   ├── ComputerPlayer.hpp
│   │   └── ComputerPlayer.cpp     # AI đánh cờ theo độ khó (Dễ / Vừa / Khó)
│   ├── core/
│   │   ├── Board.hpp, Board.cpp   # Trạng thái bàn cờ 10x9 và sinh nước hợp lệ
│   │   ├── Game.hpp, Game.cpp     # Điều phối lượt, đồng hồ, luật hòa và lưu/tải
│   │   ├── Move.hpp               # Cấu trúc nước đi
│   │   ├── Paths.hpp              # Đường dẫn thư mục lưu trữ
│   │   └── Piece.hpp              # Định nghĩa quân cờ và phe
│   ├── pieces/
│   │   ├── QuanCo.hpp             # Lớp cơ sở trừu tượng cho các quân cờ
│   │   ├── Tuong.hpp, Tuong.cpp   # Tướng
│   │   ├── Si.hpp, Si.cpp         # Sĩ
│   │   ├── Voi.hpp, Voi.cpp       # Tượng
│   │   ├── Ma.hpp, Ma.cpp         # Mã
│   │   ├── Xe.hpp, Xe.cpp         # Xe
│   │   ├── Phao.hpp, Phao.cpp     # Pháo
│   │   └── Tot.hpp, Tot.cpp       # Tốt
│   ├── ui/
│   │   ├── Application.hpp
│   │   └── Application.cpp        # Giao diện SFML, các màn hình và xử lý sự kiện
│   └── main.cpp                   # Điểm khởi chạy chương trình
├── tests/
│   ├── test_framework.hpp         # Khung kiểm thử đơn vị gọn nhẹ
│   ├── test_helpers.hpp           # Hàm hỗ trợ tạo thế cờ kiểm thử
│   ├── test_main.cpp              # Điểm chạy bộ test
│   ├── test_board.cpp             # Kiểm thử bàn cờ
│   ├── test_pieces.cpp            # Kiểm thử luật đi từng quân cờ
│   ├── test_game.cpp              # Kiểm thử trạng thái ván, hòa, lưu/tải
│   └── test_ai.cpp                # Kiểm thử bộ máy AI
├── saves/                         # (Tự tạo khi chạy) Chứa settings.txt và manual/
├── CMakeLists.txt                 # Cấu hình build CMake (>= 3.21) & tải SFML 2.6.1
├── .gitignore
└── README.md
```

### 4. Cài đặt và biên dịch trên Visual Studio 2022

#### Yêu cầu
- Windows 10/11.
- Visual Studio 2022 với workload **Desktop development with C++** và **CMake >= 3.21**.
- Kết nối Internet ở lần cấu hình đầu để CMake tải **SFML 2.6.1** qua `FetchContent`.

#### Mở và chạy dự án
1. Mở Visual Studio 2022, chọn **File → Open → Folder...** và chọn thư mục gốc chứa `CMakeLists.txt`.
2. Chờ Visual Studio cấu hình CMake và tải SFML (lần đầu).
3. Chọn cấu hình **x64-Release** (hoặc **x64-Debug**) và target khởi chạy **XiangqiOOP.exe**.
4. Chọn **Build → Build All** để biên dịch, sau đó nhấn **Ctrl+F5** để chạy.

Sau khi build, CMake tự động sao chép `assets/`, các thư viện DLL của SFML và `OpenAL32.dll` vào cạnh `XiangqiOOP.exe`. Dữ liệu lưu ván và cài đặt được lưu tại thư mục `saves/` ở gốc dự án.

#### Biên dịch bằng dòng lệnh
```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```
Tệp thực thi được tạo tại `build/Release/XiangqiOOP.exe`.

### 5. Điều khiển

- **Chuột:** Chọn quân, chọn ô đích, cuộn bảng Lịch sử nước đi bằng con lăn chuột.
- **W, A, S, D** hoặc **phím mũi tên:** Di chuyển con trỏ trên bàn cờ.
- **Enter / Space:** Chọn quân, xác nhận ô đích hoặc bắt đầu ngay từ bảng hướng dẫn.
- **R:** Lật bàn cờ.
- **F5:** Lưu nhanh ván đang chơi.
- **H:** Mở bảng hướng dẫn luật di chuyển quân cờ.
- **Esc:** Về menu (hoặc quay lại màn hình trước).

---

## English

### 1. Overview

**Xiangqi OOP** is a Chinese Chess (Xiangqi) desktop game built with **C++17** using Object-Oriented Programming principles and **SFML 2.6.1** for graphics rendering, mouse/keyboard input, smooth piece movement animations, background music, and sound effects.

- **University:** University of Science, VNU-HCM — Faculty of Interdisciplinary Science
- **Course:** Object-Oriented Programming Methods 2
- **Instructor:** Dr. Trương Toàn Thịnh

### 2. Key Features

- **Multiple Game Modes:**
  - **VS Bot (PvE)** with 3 difficulty levels (*Easy*, *Medium*, *Hard*).
  - **2 Players (PvP)** on the same device.
  - **Endgame Puzzles** featuring 5 classic mate-in-N challenges (*Twin Rooks Capture the General*, *Horse, Guard and Cannon*, *Iron Gate*, *Heaven and Earth Cannons*, *Cannon and Horse Duel*) with persistent solved badges.
- **Pre-Game Briefing Modal:** Displays mode/puzzle details, rules, and shortcuts before starting; the turn timer remains paused until the player clicks **Start Playing / Start Puzzle**.
- **Complete Xiangqi Rules:** Full movement rules for all 7 piece types (General, Advisor, Elephant, Horse, Rook, Cannon, Soldier), general safety enforcement (no self-check or facing generals), and draw detection (threefold repetition and insufficient mating material).
- **Visual Board Aids:**
  - File coordinates (`1–9`) along both board edges that update automatically when flipping the board.
  - Clear distinction between empty legal destinations (green dots) and capturable pieces (red/orange rings).
  - Last-move highlights, pulsing check warning, smooth eased move animation, and hand cursor feedback on interactive controls.
- **Turn Timer & Progress Bar:** `02:00` (120 seconds) per turn with a color-coded progress bar (green → amber → red) and pulsing low-time warning under 15 seconds; running out of time loses the match.
- **Scrollable Move History:** Traditional move notation (`B7.1`, `P2-5`, `M7/3`, etc.) with mouse wheel scrolling, up/down buttons, and a scrollbar.
- **Manual Save & Load:** Press **F5** or click **Save Game** to save resumable matches in `saves/manual/`, with an exit confirmation modal when leaving an unsaved match.
- **Audio & Settings:** Step-based volume controls (`0% – 100%`) independently for sound effects and music, instant **Vietnamese / English** switching, and selectable board backgrounds.

### 3. Project Structure

```text
Chess/
├── assets/
│   ├── font/
│   │   ├── dearpix-2-01.otf       # Primary font with Vietnamese support
│   │   └── VT323-Regular.ttf      # Fallback font
│   ├── board.png                  # Xiangqi board image
│   ├── manhinhchinh1.png          # Startup screen background
│   ├── nentron_banco.png          # Board background 1
│   ├── nentron_banco2.png         # Board background 2
│   ├── nut_menu.png, nut_ready.png
│   ├── red_*.png, black_*.png     # 14 Red and Black piece sprites
│   ├── ambient.wav                # Background music
│   ├── move.wav                   # Piece move sound effect
│   └── capture.wav                # Piece capture sound effect
├── src/
│   ├── ai/
│   │   ├── ComputerPlayer.hpp
│   │   └── ComputerPlayer.cpp     # AI move evaluation & search (Easy / Medium / Hard)
│   ├── core/
│   │   ├── Board.hpp, Board.cpp   # 10x9 board state & legal move generation
│   │   ├── Game.hpp, Game.cpp     # Turn loop, clocks, draw rules & save/load
│   │   ├── Move.hpp               # Move representation
│   │   ├── Paths.hpp              # Save directory resolution
│   │   └── Piece.hpp              # Piece type & side definitions
│   ├── pieces/
│   │   ├── QuanCo.hpp             # Abstract base class for all pieces
│   │   ├── Tuong.hpp, Tuong.cpp   # General
│   │   ├── Si.hpp, Si.cpp         # Advisor
│   │   ├── Voi.hpp, Voi.cpp       # Elephant
│   │   ├── Ma.hpp, Ma.cpp         # Horse
│   │   ├── Xe.hpp, Xe.cpp         # Rook
│   │   ├── Phao.hpp, Phao.cpp     # Cannon
│   │   └── Tot.hpp, Tot.cpp       # Soldier
│   ├── ui/
│   │   ├── Application.hpp
│   │   └── Application.cpp        # SFML window, screens, rendering & input handling
│   └── main.cpp                   # Program entry point
├── tests/
│   ├── test_framework.hpp         # Lightweight unit test framework
│   ├── test_helpers.hpp           # Test board setup helpers
│   ├── test_main.cpp              # Test suite entry point
│   ├── test_board.cpp             # Board tests
│   ├── test_pieces.cpp            # Piece movement rule tests
│   ├── test_game.cpp              # Match state, draw & save/load tests
│   └── test_ai.cpp                # AI behavior tests
├── saves/                         # (Created at runtime) Stores settings.txt & manual/
├── CMakeLists.txt                 # CMake (>= 3.21) config & SFML 2.6.1 FetchContent
├── .gitignore
└── README.md
```

### 4. Building & Running (Visual Studio 2022)

#### Prerequisites
- Windows 10/11.
- Visual Studio 2022 with the **Desktop development with C++** workload and **CMake >= 3.21**.
- Internet connection on the first configure step so CMake can fetch **SFML 2.6.1** via `FetchContent`.

#### Open & Run in Visual Studio
1. Open Visual Studio 2022, select **File → Open → Folder...**, and choose the repository root containing `CMakeLists.txt`.
2. Wait for CMake configuration and SFML download (first time only).
3. Select **x64-Release** (or **x64-Debug**) and set the startup target to **XiangqiOOP.exe**.
4. Choose **Build → Build All**, then press **Ctrl+F5** to launch.

Post-build steps automatically copy `assets/`, SFML runtime DLLs, and `OpenAL32.dll` next to `XiangqiOOP.exe`. Saved games and settings are stored in the project's `saves/` directory.

#### Command-Line Build
```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```
The compiled executable is created at `build/Release/XiangqiOOP.exe`.

### 5. Controls

- **Mouse:** Click to select/move pieces; scroll the mouse wheel over Move History to browse earlier turns.
- **W, A, S, D** or **Arrow Keys:** Move the board cursor.
- **Enter / Space:** Select a piece, confirm a move, or start from the pre-game briefing modal.
- **R:** Flip the board perspective.
- **F5:** Quick-save the current match.
- **H:** Open piece movement rules.
- **Esc:** Return to menu or previous screen.
