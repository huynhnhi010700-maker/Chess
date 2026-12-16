#include "Application.hpp"
#include "../core/Game.hpp"
#include "../core/Paths.hpp"
#include "../ai/ComputerPlayer.hpp"
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>
#include <ctime>
#include <iomanip>
#include <cwctype>
#include <utility>

class Application {
public:
    Application():window(sf::VideoMode(1250,940),"CO TUONG OOP - XIANGQI",sf::Style::Titlebar|sf::Style::Close){
        window.setFramerateLimit(60);window.setVerticalSyncEnabled(true);
        if(!(font.loadFromFile("assets/font/dearpix-2-01.otf") || font.loadFromFile("assets/font/VT323-Regular.ttf") || font.loadFromFile("assets/VT323-Regular.ttf") || font.loadFromFile("C:/Windows/Fonts/consola.ttf") || font.loadFromFile("C:/Windows/Fonts/arial.ttf")))std::cerr<<"Khong tai duoc font!\n";
        if(!startupBackground.loadFromFile("assets/manhinhchinh1.png"))std::cerr<<"Khong tai duoc nen: assets/manhinhchinh1.png\n";
        if(!backgroundOne.loadFromFile("assets/nentron_banco.png"))std::cerr<<"Khong tai duoc nen: assets/nentron_banco.png\n";
        if(!backgroundTwo.loadFromFile("assets/nentron_banco2.png"))std::cerr<<"Khong tai duoc nen: assets/nentron_banco2.png\n";
        if(!boardImage.loadFromFile("assets/board.png"))std::cerr<<"Khong tai duoc ban co: assets/board.png\n";
        const std::string files[2][8]={
            {"","assets/red_general.png","assets/red_advisor.png","assets/red_elephant.png","assets/red_horse.png","assets/red_rook.png","assets/red_cannon.png","assets/red_soldier.png"},
            {"","assets/black_general.png","assets/black_advisor.png","assets/black_elephant.png","assets/black_horse.png","assets/black_rook.png","assets/black_cannon.png","assets/black_soldier.png"}
        };
        for(int side=0;side<2;++side)for(int type=1;type<=7;++type){
            sf::Image pieceImage;
            if(!pieceImage.loadFromFile(files[side][type])){std::cerr<<"Khong tai duoc quan co: "<<files[side][type]<<'\n';continue;}
            const auto corner=pieceImage.getPixel(0,0);
            if(corner.r==0&&corner.g==0&&corner.b==0)pieceImage.createMaskFromColor(sf::Color::Black);
            pieces[side][type].loadFromImage(pieceImage);
        }
        clickBuffer.loadFromFile("assets/move.wav");captureBuffer.loadFromFile("assets/capture.wav");sound.setVolume(55);
        landscape.loadFromFile("assets/autumn_pixel.png");landscape.setSmooth(false);
        if(!bgMusic.openFromFile("assets/ambient.wav"))std::cerr<<"Khong tai duoc nhac nen: assets/ambient.wav\n";
        bgMusic.setLoop(true);bgMusic.setVolume(20);
        loadSettings();updateAudio();
        cursorsLoaded_=arrowCursor_.loadFromSystem(sf::Cursor::Arrow)&&handCursor_.loadFromSystem(sf::Cursor::Hand);
        if(cursorsLoaded_)window.setMouseCursor(arrowCursor_);
        game.start(Game::HumanVsHuman,120);
    }
    void run(){sf::Clock delta;while(window.isOpen()){
        float dt=std::min(delta.restart().asSeconds(),.1f);
        sf::Event event;while(window.pollEvent(event)){if(event.type==sf::Event::Closed)window.close();else if(event.type==sf::Event::MouseMoved){const auto p=window.mapPixelToCoords({event.mouseMove.x,event.mouseMove.y});mousePos={int(p.x),int(p.y)};}else if(event.type==sf::Event::MouseWheelScrolled){handleMouseWheel(event.mouseWheelScroll.delta,event.mouseWheelScroll.x,event.mouseWheelScroll.y);}else if(event.type==sf::Event::TextEntered && screen==Setup)typeName(event.text.unicode);else if(event.type==sf::Event::KeyPressed)key(event.key.code);else if(event.type==sf::Event::MouseButtonPressed&&event.mouseButton.button==sf::Mouse::Left)click(event.mouseButton.x,event.mouseButton.y);}
        update(dt);
        updateCursor();
        window.clear(sf::Color(18,28,39));drawBackdrop();if(screen==Startup)drawStartup();else if(screen==Menu)drawMenu();else if(screen==PuzzleSelect)drawPuzzleSelect();else if(screen==Help)drawHelp();else if(screen==About)drawAbout();else if(screen==History)drawHistory();else if(screen==Settings)drawSettings();else if(screen==Result){drawMatch();drawResult();}else if(screen==Setup)drawSetup();else drawMatch();window.display();
    }}
    void update(float dt){
        if(isAnimatingMove_){
            animElapsed_+=dt;
            if(animElapsed_>=animDuration_){animElapsed_=animDuration_;isAnimatingMove_=false;}
        }
        if(screen==Match&&game.state==Game::Playing&&!showExitConfirmModal_&&!showPreGameGuide_){
            matchElapsed+=dt;
            const Piece::Side turnBeforeTick=game.turn;
            if(!puzzleMode_){
                float& clock=game.turn==Piece::Red?game.redTime:game.blackTime;
                if(clock<=dt){
                    clock=0.f;
                    game.state=game.turn==Piece::Red?Game::RedTimeout:Game::BlackTimeout;
                }else game.tick(dt);
            }
            if(game.turn!=turnBeforeTick){resetSelection();botDelayClock.restart();}
            if(game.state!=Game::Playing)endMatch();
            else if(!isAnimatingMove_&&game.mode==Game::HumanVsAI&&game.turn==Piece::Black&&botDelayClock.getElapsedTime().asSeconds()>=0.65f){Move m=ai.choose(game.board,Piece::Black,puzzleMode_?puzzleInfo(selectedPuzzle_).difficulty:difficulty);make(m);}
        }
    }
private:
    enum Screen { Startup, Menu, PuzzleSelect, Match, Help, About, History, Settings, Result, Setup };
    sf::RenderWindow window;
    sf::Font font;
    sf::Texture boardImage,landscape,startupBackground,backgroundOne,backgroundTwo;
    sf::Music bgMusic;
    sf::Cursor arrowCursor_,handCursor_;
    bool cursorsLoaded_=false,isHandCursor_=false;
    bool english=false,musicEnabled=true,effectsEnabled=true,backgroundTwoSelected=false;
    int effectsVolume_=75,musicVolume_=25;
    bool puzzleCompleted_[5]={false,false,false,false,false};
    int historyScrollOffset_=0;
    int difficulty=1,menuMode=0,selectedSave=0,editField=0;
    std::wstring entry[3]={L"Nguoi choi 1",L"Nguoi choi 2",L"Van co 1"};
    sf::Vector2i mousePos;
    sf::Texture pieces[2][8];
    sf::SoundBuffer clickBuffer,captureBuffer;
    sf::Sound sound;
    Game game;
    ComputerPlayer ai;
    Screen screen=Startup;
    Screen aboutReturnScreen=Menu;
    Screen setupReturnScreen=Menu;
    bool allowModeSelectInMatchDetails_=true;
    int cursorR=9,cursorC=4,selR=-1,selC=-1;
    std::vector<Move> options;
    bool savedEnd=false;
    bool isBoardFlipped_=false;
    bool puzzleMode_=false,puzzleSolved_=false;
    bool hasUnsavedChanges_=false;
    bool showExitConfirmModal_=false;
    bool showPreGameGuide_=false;
    Screen preGameGuideReturnScreen_=Menu;
    bool isAnimatingMove_=false;
    int animFromRow_=0,animFromCol_=0,animToRow_=0,animToCol_=0;
    float animElapsed_=0.0f,animDuration_=0.16f;
    Piece::Type animPieceType_=Piece::Empty;
    Piece::Side animPieceSide_=Piece::None;
    int selectedPuzzle_=0,puzzleRedMoves_=0;
    float matchElapsed=0.f;
    std::wstring resultReason;
    sf::Clock noticeClock;
    // Let the red move render before the computer responds.
    sf::Clock botDelayClock;
    std::wstring saveNotice;
    std::wstring setupError;
    bool saveNameEdited=false;
    bool saveNoticeError=false;
    std::vector<std::string> historyFiles;
    int historyPage=0;
    std::string namedSlot;
    // Original repository board frame and 80 px intersection spacing.
    const float bx=24,by=18,ox=80,oy=90,step=80;

    std::pair<int,int> boardToView(int row,int col) const {
        return isBoardFlipped_?std::make_pair(9-row,8-col):std::make_pair(row,col);
    }
    std::pair<int,int> viewToBoard(int vRow,int vCol) const {
        return isBoardFlipped_?std::make_pair(9-vRow,8-vCol):std::make_pair(vRow,vCol);
    }
    void moveCursorView(int rowDelta,int colDelta){
        auto view=boardToView(cursorR,cursorC);
        view.first=std::clamp(view.first+rowDelta,0,9);
        view.second=std::clamp(view.second+colDelta,0,8);
        const auto board=viewToBoard(view.first,view.second);
        cursorR=board.first;cursorC=board.second;
    }

    void text(const std::wstring& s,float x,float y,unsigned size,sf::Color color=sf::Color(36,20,9),bool centered=false){
        sf::Text t(s,font,size);t.setFillColor(color);t.setPosition(std::round(x),std::round(y));
        if(centered){auto b=t.getLocalBounds();t.setOrigin(b.left+b.width/2.f,0);}window.draw(t);
    }
    void centeredText(const std::wstring& s,float cx,float cy,unsigned size,sf::Color color=sf::Color::White){
        sf::Text t(s,font,size);t.setFillColor(color);
        const sf::FloatRect b=t.getLocalBounds();
        t.setOrigin(b.left+b.width/2.0f,b.top+b.height/2.0f);
        t.setPosition(cx,cy);window.draw(t);
    }
    void leftCenteredText(const std::wstring& s,float x,float cy,unsigned size,sf::Color color=sf::Color(36,20,9)){
        sf::Text t(s,font,size);t.setFillColor(color);
        const sf::FloatRect b=t.getLocalBounds();
        t.setOrigin(b.left,b.top+b.height/2.f);
        t.setPosition(x,cy);window.draw(t);
    }
    void fittedCenteredText(const std::wstring& s,float cx,float cy,float maxWidth,unsigned size,sf::Color color){
        sf::Text t(s,font,size);t.setFillColor(color);
        sf::FloatRect bounds=t.getLocalBounds();
        while(size>10&&bounds.width>maxWidth){
            --size;t.setCharacterSize(size);bounds=t.getLocalBounds();
        }
        t.setOrigin(bounds.left+bounds.width/2.f,bounds.top+bounds.height/2.f);
        t.setPosition(cx,cy);window.draw(t);
    }
    void fittedLeftText(const std::wstring& s,float x,float y,float maxWidth,unsigned size,sf::Color color){
        sf::Text t(s,font,size);t.setFillColor(color);
        sf::FloatRect bounds=t.getLocalBounds();
        while(size>10&&bounds.width>maxWidth){
            --size;t.setCharacterSize(size);bounds=t.getLocalBounds();
        }
        t.setPosition(std::round(x),std::round(y));window.draw(t);
    }
    void rect(float x,float y,float w,float h,sf::Color fill,float radius=0){(void)radius;sf::RectangleShape r(sf::Vector2f(w,h));r.setPosition(x,y);r.setFillColor(fill);window.draw(r);}
    void button(const std::wstring& label,float x,float y,float w,float h,bool active=false,bool enableHover=true,unsigned textSize=25){
        bool over=enableHover&&hit(mousePos.x,mousePos.y,x,y,w,h);
        rect(x+3,y+4,w,h,sf::Color(79,48,24,150));
        rect(x,y,w,h,active?sf::Color(223,178,120):over?sf::Color(217,170,112):sf::Color(200,150,90));
        const sf::Color border=active?sf::Color(166,44,33):sf::Color(110,64,30);
        const float thickness=active?5.f:3.f;
        rect(x,y,w,thickness,border);rect(x,y+h-thickness,w,thickness,border);
        rect(x,y,thickness,h,border);rect(x+w-thickness,y,thickness,h,border);
        fittedCenteredText(label,x+w/2,y+h/2.f,w-16.f,textSize,sf::Color(36,20,9));
    }
    void woodButton(const std::wstring& label,float x,float y,float w,float h,unsigned textSize=25){
        const bool over=hit(mousePos.x,mousePos.y,x,y,w,h);
        rect(x+4,y+5,w,h,sf::Color(79,48,24,150));
        rect(x,y,w,h,over?sf::Color(217,170,112):sf::Color(200,150,90));
        rect(x,y,w,3,sf::Color(110,64,30));
        rect(x,y+h-3,w,3,sf::Color(110,64,30));
        rect(x,y,3,h,sf::Color(110,64,30));rect(x+w-3,y,3,h,sf::Color(110,64,30));
        fittedCenteredText(label,x+w/2,y+h/2.f,w-16.f,textSize,sf::Color(36,20,9));
    }
    void disabledButton(const std::wstring& label,float x,float y,float w,float h){
        rect(x,y,w,h,sf::Color(216,194,159));
        rect(x,y,w,2,sf::Color(181,156,122));rect(x,y+h-2,w,2,sf::Color(181,156,122));
        rect(x,y,2,h,sf::Color(181,156,122));rect(x+w-2,y,2,h,sf::Color(181,156,122));
        fittedCenteredText(label,x+w/2,y+h/2.f,w-16.f,25,sf::Color(156,132,102));
    }
    void difficultyButton(const std::wstring& label,float x,float y,float w,float h,bool selected){
        const bool over=hit(mousePos.x,mousePos.y,x,y,w,h);
        rect(x+3,y+4,w,h,sf::Color(79,48,24,150));
        const sf::Color fill=selected?sf::Color(110,63,29):over?sf::Color(217,170,112):sf::Color(200,150,90);
        const sf::Color border=selected?sf::Color(59,30,11):sf::Color(110,64,30);
        rect(x,y,w,h,fill);
        rect(x,y,w,3,border);rect(x,y+h-3,w,3,border);
        rect(x,y,3,h,border);rect(x+w-3,y,3,h,border);
        fittedCenteredText(label,x+w/2,y+h/2.f,w-16.f,25,selected?sf::Color(247,232,206):sf::Color(36,20,9));
    }
    void coloredButton(const std::wstring& label,float x,float y,float w,float h,sf::Color base,unsigned textSize=25){
        const bool over=hit(mousePos.x,mousePos.y,x,y,w,h);
        rect(x+5,y+6,w,h,sf::Color(79,48,24,150));
        sf::Color fill=over?sf::Color(185,58,48):base;
        rect(x,y,w,h,fill);
        rect(x,y,w,4,sf::Color(92,22,15));rect(x,y+h-4,w,4,sf::Color(92,22,15));
        rect(x,y,4,h,sf::Color(92,22,15));rect(x+w-4,y,4,h,sf::Color(92,22,15));
        fittedCenteredText(label,x+w/2,y+h/2.f,w-16.f,textSize,sf::Color(247,232,206));
    }
    bool hit(int mx,int my,float x,float y,float w,float h){return mx>=x&&my>=y&&mx<x+w&&my<y+h;}
    void notify(const std::wstring& message,bool ok=true){saveNotice=message;saveNoticeError=!ok;noticeClock.restart();std::cout<<(ok?"[SAVE OK] ":"[SAVE ERROR] ")<<utf8(message)<<"\n";}
    // Only the player may create a resumable save (F5 or the Save button).
    // Manual saves are isolated from old autosaves and completed-game archives.
    std::filesystem::path manualDirectory() const { return saveDirectory() / "manual"; }
    bool saveCurrent(){
        if(game.state!=Game::Playing){
            notify(tr(L"VÁN ĐÃ KẾT THÚC - KHÔNG THỂ LƯU",L"FINISHED GAME CANNOT BE SAVED"),false);
            return false;
        }
        std::error_code ec;
        std::filesystem::create_directories(manualDirectory(),ec);
        if(ec){notify(tr(L"KHÔNG TẠO ĐƯỢC THƯ MỤC LƯU",L"CANNOT CREATE SAVE FOLDER"),false);return false;}
        if(namedSlot.empty()){
            // Guard against accidentally overwriting another manually saved game.
            if(nameAlreadySaved(wide(game.saveLabel))){
                notify(tr(L"TÊN VÁN BỊ TRÙNG - KHÔNG GHI ĐÈ",L"DUPLICATE NAME - SAVE CANCELLED"),false);
                return false;
            }
            std::time_t stamp=std::time(nullptr);std::tm tm{};
#ifdef _WIN32
            localtime_s(&tm,&stamp);
#else
            localtime_r(&stamp,&tm);
#endif
            std::ostringstream suffix;
            suffix<<std::put_time(&tm,"%Y%m%d_%H%M%S");
            const std::string base=safeStem(game.saveLabel)+"_"+suffix.str();
            namedSlot=base+".txt";
            for(int serial=2;std::filesystem::exists(manualDirectory()/namedSlot);++serial)
                namedSlot=base+"_"+std::to_string(serial)+".txt";
        }
        const auto destination=manualDirectory()/std::filesystem::path(namedSlot).filename();
        const bool ok=game.save(destination.string());
        if(ok)hasUnsavedChanges_=false;
        notify(ok?tr(L"ĐÃ LƯU VÁN THÀNH CÔNG",L"GAME SAVED"):
                  tr(L"LƯU THẤT BẠI - KIỂM TRA QUYỀN GHI",L"SAVE FAILED - CHECK FILE PERMISSIONS"),ok);
        std::cout<<"Manual save: "<<destination.string()<<" -> "<<(ok?"OK":"FAILED")<<"\n";
        return ok;
    }
    // Finished games are NOT resumable. Remove their former live checkpoint.
    void removeFinishedCheckpoint(){
        if(namedSlot.empty())return;
        std::error_code ec;
        std::filesystem::remove(manualDirectory()/std::filesystem::path(namedSlot).filename(),ec);
        if(ec)std::cerr<<"Could not remove finished save: "<<ec.message()<<"\n";
        namedSlot.clear();
    }
    std::vector<std::string> availableManualSaves() const {
        std::vector<std::filesystem::path> paths;
        std::error_code ec;
        if(!std::filesystem::exists(manualDirectory(),ec))return {};
        for(std::filesystem::directory_iterator it(manualDirectory(),ec),end;!ec&&it!=end;it.increment(ec)){
            if(!it->is_regular_file()||it->path().extension()!=".txt")continue;
            Game preview;
            if(preview.load(it->path().string())&&preview.state==Game::Playing)
                paths.push_back(it->path());
        }
        std::sort(paths.begin(),paths.end(),[](const auto& a,const auto& b){
            std::error_code ea,eb;
            auto ta=std::filesystem::last_write_time(a,ea),tb=std::filesystem::last_write_time(b,eb);
            return !ea&&!eb?ta>tb:a.filename().string()>b.filename().string();
        });
        std::vector<std::string> out;
        for(const auto& path:paths)out.push_back(path.string());
        return out;
    }
    static std::string utf8(const std::wstring& x){sf::String value(x);auto bytes=value.toUtf8();return std::string(bytes.begin(),bytes.end());}
    static std::wstring wide(const std::string& x){return sf::String::fromUtf8(x.begin(),x.end()).toWideString();}
    static std::string safeStem(const std::string& x){std::string out;for(unsigned char ch:x){if((ch>='0'&&ch<='9')||(ch>='A'&&ch<='Z')||(ch>='a'&&ch<='z')||ch=='_'||ch=='-')out+=char(ch);else if(ch==' ')out+='_';}if(out.empty())out="match";return out.substr(0,35);}
    void typeName(sf::Uint32 ch){
        if(ch<32||ch==127)return;
        if(screen==Setup&&editField==1&&menuMode==0)return;
        if(entry[editField].size()<26&&ch<=0xFFFF){entry[editField].push_back(wchar_t(ch));if(editField==2)saveNameEdited=true;}
    }
    float setupFieldY(int field) const {return (allowModeSelectInMatchDetails_?326.f:260.f)+112.f*field;}
    float setupButtonsY() const {return allowModeSelectInMatchDetails_?742.f:692.f;}
    static std::wstring trimmed(const std::wstring& value){
        auto first=value.find_first_not_of(L" \t\r\n");
        if(first==std::wstring::npos)return L"";
        auto last=value.find_last_not_of(L" \t\r\n");
        return value.substr(first,last-first+1);
    }
    static std::wstring normalizedName(const std::wstring& name){
        std::wstring lower=trimmed(name);
        for(auto& ch:lower)ch=std::towlower(ch);
        return lower;
    }
    bool nameAlreadySaved(const std::wstring& name) const {
        const auto needle=normalizedName(name);
        if(needle.empty())return false;
        for(const auto& path:availableManualSaves()){
            Game preview;
            if(preview.load(path)&&normalizedName(wide(preview.saveLabel))==needle)
                return true;
        }
        return false;
    }
    std::wstring nextGameName() const {
        // Keep the generated save label in the current UI language.
        for(int n=1;n<10000;++n){
            const auto suffix=std::to_wstring(n);
            const std::wstring candidate=(english?L"Match ":L"Ván cờ ")+suffix;
            if(!nameAlreadySaved(candidate) &&
               !nameAlreadySaved(L"Ván cờ "+suffix) &&
               !nameAlreadySaved(L"Van co "+suffix) &&
               !nameAlreadySaved(L"Match "+suffix))return candidate;
        }
        return english?L"New Match":L"Ván cờ mới";
    }
    void openSetup(bool allowModeSelect,Screen returnScreen){
        allowModeSelectInMatchDetails_=allowModeSelect;
        setupReturnScreen=returnScreen;
        editField=0;setupError.clear();
        entry[0]=L""; // New matches request a name rather than recycling an old placeholder.
        entry[1]=menuMode==0?tr(L"Máy",L"Bot"):L"";
        entry[2]=nextGameName();
        saveNameEdited=false;
        screen=Setup;
    }
    void toggleLanguage(){
        english=!english;
        if(screen==Setup&&!saveNameEdited)entry[2]=nextGameName();
        saveSettings();
    }
    void openAbout(){aboutReturnScreen=screen;screen=About;}
    void closeAbout(){screen=aboutReturnScreen;}
    void confirmSetup(){
        setupError.clear();
        if(trimmed(entry[0]).empty()){
            setupError=tr(L"HÃY NHẬP TÊN NGƯỜI CHƠI ĐỎ",L"ENTER THE RED PLAYER NAME");
            editField=0;return;
        }
        if(menuMode==1 && trimmed(entry[1]).empty()){
            setupError=tr(L"HÃY NHẬP TÊN NGƯỜI CHƠI ĐEN",L"ENTER THE BLACK PLAYER NAME");
            editField=1;return;
        }
        auto label=trimmed(entry[2]);
        if(label.empty()){
            setupError=tr(L"VUI LÒNG NHẬP TÊN VÁN",L"ENTER A GAME NAME");
            editField=2;return;
        }
        if(nameAlreadySaved(label)){
            setupError=tr(L"TÊN VÁN ĐÃ TỒN TẠI - HÃY ĐỔI TÊN",L"GAME NAME EXISTS - CHOOSE ANOTHER");
            editField=2;return;
        }
        Game::Mode m=menuMode==0?Game::HumanVsAI:Game::HumanVsHuman;
        newMatch(m);
        game.redName=utf8(trimmed(entry[0]).empty()?tr(L"Người chơi 1",L"Player 1"):trimmed(entry[0]));
        game.blackName=m==Game::HumanVsAI?utf8(tr(L"Máy",L"Bot")):utf8(trimmed(entry[1]).empty()?tr(L"Người chơi 2",L"Player 2"):trimmed(entry[1]));
        game.saveLabel=utf8(label);
        showPreGameGuide_=true;
        preGameGuideReturnScreen_=Setup;
    }
    void resetSelection(){selR=-1;selC=-1;options.clear();}
    void resetMoveAnimation(){isAnimatingMove_=false;animFromRow_=animFromCol_=animToRow_=animToCol_=0;animElapsed_=0.f;animPieceType_=Piece::Empty;animPieceSide_=Piece::None;}
    void prepareMatchUi(){botDelayClock.restart();namedSlot.clear();resetSelection();resetMoveAnimation();savedEnd=false;hasUnsavedChanges_=false;showExitConfirmModal_=false;showPreGameGuide_=false;historyScrollOffset_=0;saveNotice.clear();resultReason.clear();matchElapsed=0.f;isBoardFlipped_=false;puzzleMode_=false;puzzleSolved_=false;puzzleRedMoves_=0;cursorR=9;cursorC=4;screen=Match;}
    void newMatch(Game::Mode m){game.start(m,120);prepareMatchUi();std::cout<<"New match: 120s per turn.\n";}
    void newPuzzleMatch(Game::Mode m){game.startEmpty(m,120);prepareMatchUi();std::cout<<"New puzzle: empty board.\n";}
    void endMatch(){
        if(game.state==Game::Playing||savedEnd)return;
        if(resultReason.empty()){
            if(game.state==Game::Draw)resultReason=tr(L"Hòa cờ",L"Draw");
            else if(game.state==Game::RedTimeout||game.state==Game::BlackTimeout)resultReason=tr(L"Hết giờ",L"Time out");
            else resultReason=tr(L"Chiếu bí",L"Checkmate");
        }
        savedEnd=true;removeFinishedCheckpoint();screen=Result;
        std::cout<<"Ket thuc: "<<Game::stateName(game.state)<<"\n";
    }
    void resign(){
        if(screen!=Match||game.state!=Game::Playing)return;
        if(puzzleMode_){finishPuzzle(false,tr(L"Đầu hàng",L"Resignation"));return;}
        const Piece::Side resigning=game.mode==Game::HumanVsAI?Piece::Red:game.turn;
        game.state=resigning==Piece::Red?Game::BlackWins:Game::RedWins;
        resultReason=tr(L"Đầu hàng",L"Resignation");
        resetSelection();endMatch();
    }
    void replayMatch(){
        if(puzzleMode_){startPuzzle(selectedPuzzle_);return;}
        const std::string red=game.redName,black=game.blackName,label=game.saveLabel;
        const Game::Mode mode=game.mode;
        newMatch(mode);game.redName=red;game.blackName=black;game.saveLabel=label;
        menuMode=mode==Game::HumanVsAI?0:1;
    }
    struct PuzzleInfo {const wchar_t* vi;const wchar_t* en;int redMoveLimit;int difficulty;};
    const PuzzleInfo& puzzleInfo(int index) const {
        static const PuzzleInfo puzzles[]={
            {L"Song Xa Đoạt Soái",L"Twin Rooks Capture the General",2,0},
            {L"Mã Hậu Pháo",L"Horse, Guard and Cannon",2,1},
            {L"Thiết Môn Thuyên",L"Iron Gate",2,1},
            {L"Thiên Địa Pháo",L"Heaven and Earth Cannons",3,2},
            {L"Pháo Mã Tranh Hùng",L"Cannon and Horse Duel",3,2}
        };
        return puzzles[std::clamp(index,0,4)];
    }
    sf::FloatRect puzzleCardRect(int index) const {return sf::FloatRect(300.f,226.f+88.f*index,650.f,74.f);}
    sf::FloatRect puzzleStartRect() const {return sf::FloatRect(390.f,744.f,210.f,62.f);}
    sf::FloatRect puzzleBackRect() const {return sf::FloatRect(650.f,744.f,210.f,62.f);}
    std::wstring puzzleDifficultyName(int index) const {
        const int level=puzzleInfo(index).difficulty;
        if(level==0)return tr(L"DỄ",L"EASY");
        if(level==1)return tr(L"VỪA",L"MEDIUM");
        return tr(L"KHÓ",L"HARD");
    }
    std::wstring puzzleGoal(int index) const {
        return tr(L"Chiếu bí trong ",L"Mate in ")+std::to_wstring(puzzleInfo(index).redMoveLimit)+tr(L" nước",L" moves");
    }
    void startPuzzle(int index,bool showGuide=false){
        selectedPuzzle_=std::clamp(index,0,4);
        newPuzzleMatch(Game::HumanVsAI);
        puzzleMode_=true;puzzleSolved_=false;puzzleRedMoves_=0;resultReason.clear();menuMode=0;
        game.redName=utf8(tr(L"Người chơi",L"Player"));game.blackName=utf8(tr(L"Máy",L"Bot"));game.saveLabel=utf8(puzzleInfo(selectedPuzzle_).vi);
        // Puzzle positions replace the normal 32-piece setup entirely.
        game.board.clear();
        bool overlappingPieces=false;
        auto put=[&](int r,int c,Piece::Type type,Piece::Side side){
            if(game.board.get(r,c).side!=Piece::None)overlappingPieces=true;
            game.board.set(r,c,Piece(type,side));
        };
        switch(selectedPuzzle_){
        case 0:
            put(0,3,Piece::General,Piece::Black);put(1,4,Piece::Advisor,Piece::Black);
            put(9,5,Piece::General,Piece::Red);put(1,5,Piece::Rook,Piece::Red);put(3,5,Piece::Rook,Piece::Red);put(3,3,Piece::Soldier,Piece::Red);
            break;
        case 1:
            put(0,4,Piece::General,Piece::Black);put(0,3,Piece::Advisor,Piece::Black);put(0,5,Piece::Advisor,Piece::Black);
            put(9,4,Piece::General,Piece::Red);put(2,3,Piece::Rook,Piece::Red);put(3,5,Piece::Rook,Piece::Red);put(4,4,Piece::Horse,Piece::Red);
            break;
        case 2:
            put(0,4,Piece::General,Piece::Black);put(1,4,Piece::Advisor,Piece::Black);put(2,3,Piece::Advisor,Piece::Black);
            put(9,4,Piece::General,Piece::Red);put(2,4,Piece::Rook,Piece::Red);put(3,6,Piece::Horse,Piece::Red);put(3,3,Piece::Soldier,Piece::Red);
            break;
        case 3:
            put(0,4,Piece::General,Piece::Black);put(0,3,Piece::Advisor,Piece::Black);put(1,4,Piece::Advisor,Piece::Black);
            put(9,4,Piece::General,Piece::Red);put(2,2,Piece::Cannon,Piece::Red);put(2,6,Piece::Cannon,Piece::Red);put(3,4,Piece::Rook,Piece::Red);put(4,4,Piece::Soldier,Piece::Red);
            break;
        default:
            put(0,4,Piece::General,Piece::Black);put(0,3,Piece::Advisor,Piece::Black);put(0,5,Piece::Advisor,Piece::Black);
            put(9,4,Piece::General,Piece::Red);put(2,2,Piece::Cannon,Piece::Red);put(3,3,Piece::Horse,Piece::Red);put(3,5,Piece::Rook,Piece::Red);put(4,4,Piece::Soldier,Piece::Red);
            break;
        }
        game.turn=Piece::Red;game.state=Game::Playing;game.redTime=game.blackTime=120.f;game.moves.clear();game.log.clear();game.hasLast=false;
        static constexpr int expectedPieceCounts[]={6,7,7,8,8};
        int redGenerals=0,blackGenerals=0,pieceCount=0;
        bool invalidPiecePlacement=false;
        for(int r=0;r<10;++r)for(int c=0;c<9;++c){
            const Piece piece=game.board.get(r,c);
            if(piece.side!=Piece::None)++pieceCount;
            if(piece.type==Piece::General){
                if(piece.side==Piece::Red){++redGenerals;if(r<7||r>9||c<3||c>5)invalidPiecePlacement=true;}
                else if(piece.side==Piece::Black){++blackGenerals;if(r>2||c<3||c>5)invalidPiecePlacement=true;}
            }
            if(piece.type==Piece::Advisor){
                const int palaceRow=piece.side==Piece::Red?r-7:r;
                const bool validAdvisorSquare=(palaceRow==0||palaceRow==2)?(c==3||c==5):(palaceRow==1&&c==4);
                if(!validAdvisorSquare)invalidPiecePlacement=true;
            }
            if(piece.type==Piece::Elephant&&(piece.side==Piece::Red?r<5:r>4))invalidPiecePlacement=true;
        }
        if(overlappingPieces||pieceCount!=expectedPieceCounts[selectedPuzzle_]||redGenerals!=1||blackGenerals!=1||invalidPiecePlacement||game.board.inCheck(Piece::Red)||game.board.inCheck(Piece::Black)){
            std::cerr<<"Invalid initial puzzle position: "<<selectedPuzzle_+1<<" (pieces="<<pieceCount<<")\n";
            puzzleMode_=false;showPreGameGuide_=false;screen=PuzzleSelect;resetSelection();
        }else if(showGuide){
            showPreGameGuide_=true;
            preGameGuideReturnScreen_=PuzzleSelect;
        }
    }
    void finishPuzzle(bool solved,const std::wstring& reason){
        puzzleSolved_=solved;
        if(solved&&selectedPuzzle_>=0&&selectedPuzzle_<5){puzzleCompleted_[selectedPuzzle_]=true;saveSettings();}
        resultReason=reason;game.state=solved?Game::RedWins:Game::BlackWins;
        resetSelection();savedEnd=true;screen=Result;
    }
    void make(const Move& m){
        const Piece movingPiece=game.board.get(m.fr,m.fc);const Piece::Side movingSide=game.turn;Piece captured=game.board.get(m.tr,m.tc);
        if(game.makeMove(m)){
            isAnimatingMove_=true;animFromRow_=m.fr;animFromCol_=m.fc;animToRow_=m.tr;animToCol_=m.tc;animElapsed_=0.f;animPieceType_=movingPiece.type;animPieceSide_=movingPiece.side;
            historyScrollOffset_=0;
            if(!puzzleMode_)hasUnsavedChanges_=true;
            botDelayClock.restart();if(effectsEnabled&&effectsVolume_>0){sound.stop();sound.setBuffer(captured.side==Piece::None?clickBuffer:captureBuffer);sound.setVolume(float(effectsVolume_));sound.play();}
            resetSelection();cursorR=m.tr;cursorC=m.tc;if(!game.log.empty())std::cout<<game.log.back()<<"\n";
            if(puzzleMode_){
                if(movingSide==Piece::Red)++puzzleRedMoves_;
                if(game.state!=Game::Playing){
                    const bool solved=game.state==Game::RedWins&&puzzleRedMoves_<=puzzleInfo(selectedPuzzle_).redMoveLimit;
                    finishPuzzle(solved,solved?L"":game.state==Game::Draw?tr(L"Hòa cờ",L"Draw"):tr(L"Chiếu bí",L"Checkmate"));
                }else if(movingSide==Piece::Black&&puzzleRedMoves_>=puzzleInfo(selectedPuzzle_).redMoveLimit)
                    finishPuzzle(false,tr(L"Hết số nước quy định",L"Out of moves"));
            }else endMatch();
        }
    }
    void select(int r,int c){if(isAnimatingMove_||game.state!=Game::Playing)return;if(game.mode==Game::HumanVsAI&&game.turn!=Piece::Red)return;
        if(selR>=0){for(const Move& m:options)if(m.tr==r&&m.tc==c){make(m);return;}}
        if(game.board.get(r,c).side==game.turn){selR=r;selC=c;options=game.board.legalFrom(r,c);}else resetSelection();}
    void startMatchFromGuide(){showPreGameGuide_=false;botDelayClock.restart();}
    void cancelPreGameGuide(){showPreGameGuide_=false;puzzleMode_=false;resetSelection();resetMoveAnimation();screen=preGameGuideReturnScreen_;}
    void leaveMatchToMenu(){showExitConfirmModal_=false;showPreGameGuide_=false;puzzleMode_=false;screen=Menu;resetSelection();resetMoveAnimation();}
    void requestMatchExit(){
        if(screen==Match&&!puzzleMode_&&game.state==Game::Playing&&hasUnsavedChanges_){showExitConfirmModal_=true;return;}
        leaveMatchToMenu();
    }
    void key(sf::Keyboard::Key k){
        if(showPreGameGuide_){
            if(k==sf::Keyboard::Return||k==sf::Keyboard::Space)startMatchFromGuide();
            else if(k==sf::Keyboard::Escape)cancelPreGameGuide();
            return;
        }
        if(showExitConfirmModal_){if(k==sf::Keyboard::Escape)showExitConfirmModal_=false;return;}
        if(k==sf::Keyboard::Escape){if(screen==Result)return;if(screen==PuzzleSelect){screen=Menu;return;}if(screen==About){closeAbout();return;}if(screen==Setup){screen=setupReturnScreen;return;}if(screen==Match){requestMatchExit();return;}screen=Menu;resetSelection();return;}
        if(screen==Setup){
            if(k==sf::Keyboard::Tab){editField=(editField+1)%3; if(menuMode==0&&editField==1)editField=2;}
            else if(k==sf::Keyboard::BackSpace){if(!(editField==1&&menuMode==0)&&!entry[editField].empty()){entry[editField].pop_back();if(editField==2)saveNameEdited=true;}}
            else if(k==sf::Keyboard::Return){confirmSetup();}
        }else if(screen==Match){
            if(k==sf::Keyboard::R)isBoardFlipped_=!isBoardFlipped_;
            else if(k==sf::Keyboard::W||k==sf::Keyboard::Up)moveCursorView(-1,0);
            else if(k==sf::Keyboard::S||k==sf::Keyboard::Down)moveCursorView(1,0);
            else if(k==sf::Keyboard::A||k==sf::Keyboard::Left)moveCursorView(0,-1);
            else if(k==sf::Keyboard::D||k==sf::Keyboard::Right)moveCursorView(0,1);
            else if(k==sf::Keyboard::Return||k==sf::Keyboard::Space)select(cursorR,cursorC);
            else if(k==sf::Keyboard::F5&&!puzzleMode_)saveCurrent();
            else if(k==sf::Keyboard::H)screen=Help;
        }else if(screen==Menu){
            if(k==sf::Keyboard::Num1||k==sf::Keyboard::Numpad1)menuMode=0;
            if(k==sf::Keyboard::Num2||k==sf::Keyboard::Numpad2)menuMode=1;
            if(k==sf::Keyboard::Return)openSetup(false,Menu);
            if(k==sf::Keyboard::L)openHistory();
            if(k==sf::Keyboard::E)toggleLanguage();
            if(k==sf::Keyboard::O)screen=Settings;
        }
    }
    void loadLast(){
        auto saves=availableManualSaves();
        if(saves.empty()||!game.load(saves.front())){openSetup(true,Startup);return;}
        screen=Match;matchElapsed=0.f;resultReason.clear();puzzleMode_=false;resetSelection();resetMoveAnimation();savedEnd=false;hasUnsavedChanges_=false;showExitConfirmModal_=false;showPreGameGuide_=false;historyScrollOffset_=0;
        namedSlot=std::filesystem::path(saves.front()).filename().string();
    }
    // The startup Replay button resumes the most recent MANUAL checkpoint only.
    void replayFromStartup(){loadLast();}
    void openHistory(){
        // Ignore legacy autosaves, README, settings and finished games.
        puzzleMode_=false;
        historyFiles=availableManualSaves();
        historyPage=0;selectedSave=0;screen=History;
    }
    void click(int x,int y){
        if(showPreGameGuide_){
            const sf::Vector2f point=window.mapPixelToCoords({x,y});
            if(preGameStartButtonRect().contains(point))startMatchFromGuide();
            else if(preGameBackButtonRect().contains(point))cancelPreGameGuide();
            return;
        }
        if(showExitConfirmModal_){
            const sf::Vector2f point=window.mapPixelToCoords({x,y});
            if(exitSaveButtonRect().contains(point)){
                if(saveCurrent())leaveMatchToMenu();
            }else if(exitSkipButtonRect().contains(point))leaveMatchToMenu();
            else if(exitCancelButtonRect().contains(point))showExitConfirmModal_=false;
            return;
        }
        if(screen==Setup){
            if(allowModeSelectInMatchDetails_&&hit(x,y,363,194,250,58)){menuMode=0;entry[1]=tr(L"Máy",L"Bot");if(editField==1)editField=0;saveSettings();}
            else if(allowModeSelectInMatchDetails_&&hit(x,y,633,194,250,58)){menuMode=1;if(entry[1]==tr(L"Máy",L"Bot"))entry[1].clear();saveSettings();}
            else if(allowModeSelectInMatchDetails_&&menuMode==0&&hit(x,y,390,262,150,50)){difficulty=0;saveSettings();}
            else if(allowModeSelectInMatchDetails_&&menuMode==0&&hit(x,y,550,262,150,50)){difficulty=1;saveSettings();}
            else if(allowModeSelectInMatchDetails_&&menuMode==0&&hit(x,y,710,262,150,50)){difficulty=2;saveSettings();}
            else if(hit(x,y,363,setupFieldY(0)+30.f,520,65))editField=0;
            else if(menuMode==1&&hit(x,y,363,setupFieldY(1)+30.f,520,65))editField=1;
            else if(hit(x,y,363,setupFieldY(2)+30.f,520,65))editField=2;
            else if(hit(x,y,390,setupButtonsY(),210,60))confirmSetup();
            else if(hit(x,y,650,setupButtonsY(),210,60))screen=setupReturnScreen;
            return;
        }
        if(screen==Startup){
            const sf::Vector2f point=window.mapPixelToCoords({x,y});
            if(topExitRect().contains(point)){window.close();return;}
            if(topLanguageRect().contains(point)){toggleLanguage();return;}
            if(topAboutRect().contains(point)){openAbout();return;}
            if(hit(x,y,350,760,240,64)){openSetup(true,Startup);return;}
            if(hit(x,y,660,760,240,64)){screen=Menu;return;}
            return;
        }
        if(screen==Menu){
            const sf::Vector2f point=window.mapPixelToCoords({x,y});
            if(topExitRect().contains(point)){window.close();return;}
            if(topLanguageRect().contains(point)){toggleLanguage();return;}
            if(topAboutRect().contains(point)){openAbout();return;}
            if(hit(x,y,423,310,195,66)){menuMode=0;saveSettings();return;}
            if(hit(x,y,633,310,195,66)){menuMode=1;saveSettings();return;}
            if(menuMode==0)for(int i=0;i<3;++i)if(hit(x,y,405+i*143,450,135,58)){difficulty=i;saveSettings();return;}
            if(hit(x,y,412,567,410,68)){openSetup(false,Menu);return;}
            if(hit(x,y,412,653,198,65)){openHistory();return;}
            if(hit(x,y,624,653,198,65)){selectedPuzzle_=-1;screen=PuzzleSelect;return;}
            if(hit(x,y,412,736,196,62)){screen=Help;return;}
            if(hit(x,y,626,736,196,62)){screen=Settings;return;}
        }else if(screen==PuzzleSelect){
            const sf::Vector2f point=window.mapPixelToCoords({x,y});
            for(int i=0;i<5;++i)if(puzzleCardRect(i).contains(point)){selectedPuzzle_=i;return;}
            if(selectedPuzzle_>=0&&puzzleStartRect().contains(point)){startPuzzle(selectedPuzzle_,true);return;}
            if(puzzleBackRect().contains(point)){screen=Menu;return;}
        }else if(screen==Settings){
            if(hit(x,y,685,247,48,62)){adjustEffectsVolume(-25);}
            else if(hit(x,y,737,247,106,62)){setEffectsVolume(effectsVolume_>0?0:75);}
            else if(hit(x,y,847,247,48,62)){adjustEffectsVolume(25);}
            else if(hit(x,y,685,345,48,62)){adjustMusicVolume(-25);}
            else if(hit(x,y,737,345,106,62)){setMusicVolume(musicVolume_>0?0:25);}
            else if(hit(x,y,847,345,48,62)){adjustMusicVolume(25);}
            else if(hit(x,y,685,443,210,62))toggleLanguage();
            else if(hit(x,y,685,541,210,62)){backgroundTwoSelected=!backgroundTwoSelected;saveSettings();}
            else if(hit(x,y,495,691.5f,260,58)){screen=Menu;}
        }else if(screen==Help){
            const sf::Vector2f point=window.mapPixelToCoords({x,y});
            if(helpBackButtonRect().contains(point)){screen=Menu;return;}
        }
        else if(screen==About){
            const sf::Vector2f point=window.mapPixelToCoords({x,y});
            if(aboutBackButtonRect().contains(point)){closeAbout();return;}
        }
        else if(screen==History){
            const float rowStart=245.f+(770.f-(190.f*3.f+14.f*2.f))/2.f;
            if(hit(x,y,rowStart+2.f*(190.f+14.f),758,190,66)){screen=Menu;return;}
            if(hit(x,y,rowStart,758,190,66)){if(selectedSave>=0&&selectedSave<int(historyFiles.size())){
                if(game.load(historyFiles[selectedSave])&&game.state==Game::Playing){ // Manually saved active game only
                    // Keep the saved clocks and active turn when resuming.
                    screen=Match;matchElapsed=0.f;resultReason.clear();puzzleMode_=false;resetSelection();resetMoveAnimation();savedEnd=false;hasUnsavedChanges_=false;showExitConfirmModal_=false;showPreGameGuide_=false;historyScrollOffset_=0;namedSlot=std::filesystem::path(historyFiles[selectedSave]).filename().string();
                }
            }return;}
            if(hit(x,y,rowStart+190.f+14.f,758,190,66)){
                if(selectedSave>=0&&selectedSave<int(historyFiles.size())){
                    const int deletedIndex=selectedSave;
                    std::error_code ec;
                    const bool removed=std::filesystem::remove(historyFiles[deletedIndex],ec);
                    if(removed&&!ec){
                        historyFiles=availableManualSaves();
                        if(historyFiles.empty()){historyPage=0;selectedSave=0;}
                        else{
                            const int maxPage=(int(historyFiles.size())-1)/6;
                            historyPage=std::clamp(historyPage,0,maxPage);
                            selectedSave=std::clamp(deletedIndex,historyPage*6,std::min(int(historyFiles.size())-1,historyPage*6+5));
                        }
                    }
                }
                return;
            }
            const float pagerStart=245.f+(770.f-(54.f+14.f+72.f+14.f+54.f))/2.f;
            if(hit(x,y,pagerStart,688,54,48)){historyPage=std::max(0,historyPage-1);return;}
            if(hit(x,y,pagerStart+54.f+14.f+72.f+14.f,688,54,48)){if((historyPage+1)*6<int(historyFiles.size()))++historyPage;return;}
            for(int i=0;i<6;++i){int idx=historyPage*6+i;
                if(idx<int(historyFiles.size())&&hit(x,y,310,225+i*71,640,58)){selectedSave=idx;return;}}
        }else if(screen==Result){
            const sf::Vector2f point=window.mapPixelToCoords({x,y});
            if(resultReplayRect().contains(point)){
                if(puzzleMode_){if(puzzleSolved_&&selectedPuzzle_<4)startPuzzle(selectedPuzzle_+1,true);else startPuzzle(selectedPuzzle_,false);}
                else replayMatch();
                return;
            }
            if(resultMenuRect().contains(point)){puzzleMode_=false;screen=Menu;resetSelection();resetMoveAnimation();return;}
            return;
        }else if(screen==Match){
            if(game.state!=Game::Playing)return;
            const sf::Vector2f point=window.mapPixelToCoords({x,y});
            if(moveHistoryUpRect().contains(point)){scrollMoveHistory(1);return;}
            if(moveHistoryDownRect().contains(point)){scrollMoveHistory(-1);return;}
            if(matchFlipRect().contains(point)){isBoardFlipped_=!isBoardFlipped_;return;}
            if(matchResignRect().contains(point)){resign();return;}
            if(matchSaveRect().contains(point)){if(puzzleMode_)startPuzzle(selectedPuzzle_);else saveCurrent();return;}
            if(matchMenuRect().contains(point)){requestMatchExit();return;}
            const int viewCol=int(std::round((point.x-bx-ox)/step)),viewRow=int(std::round((point.y-by-oy)/step));
            if(!isAnimatingMove_&&game.board.inBounds(viewRow,viewCol)){const float px=bx+ox+viewCol*step,py=by+oy+viewRow*step;
                if(std::abs(point.x-px)<=36&&std::abs(point.y-py)<=36){const auto board=viewToBoard(viewRow,viewCol);cursorR=board.first;cursorC=board.second;select(board.first,board.second);}}
        }
    }
    std::wstring timeString(float sec){int s=int(std::ceil(std::max(0.f,sec)));std::wostringstream o;if(s/60<10)o<<L"0";o<<(s/60)<<L":";if(s%60<10)o<<L"0";o<<s%60;return o.str();}
    std::wstring durationString(float sec){const int s=std::max(0,int(sec));std::wostringstream o;if(s/60<10)o<<L"0";o<<(s/60)<<L":";if(s%60<10)o<<L"0";o<<s%60;return o.str();}
    std::wstring tr(const wchar_t* vi,const wchar_t* en)const{return english?std::wstring(en):std::wstring(vi);}
    float rightColumnCenteredLeft(float boxWidth) const {return 858.f+(370.f-boxWidth)/2.f;}
    sf::FloatRect matchFlipRect() const {return sf::FloatRect(rightColumnCenteredLeft(330.f),631.f,158.f,48.f);}
    sf::FloatRect matchResignRect() const {return sf::FloatRect(rightColumnCenteredLeft(330.f)+172.f,631.f,158.f,48.f);}
    sf::FloatRect matchSaveRect() const {return sf::FloatRect(rightColumnCenteredLeft(330.f),716.f,330.f,48.f);}
    sf::FloatRect matchMenuRect() const {return sf::FloatRect(rightColumnCenteredLeft(330.f),801.f,330.f,48.f);}
    sf::FloatRect moveHistoryBoxRect() const {return sf::FloatRect(rightColumnCenteredLeft(337.f),314.f,337.f,236.f);}
    sf::FloatRect moveHistoryUpRect() const {return sf::FloatRect(rightColumnCenteredLeft(337.f)+337.f-58.f,276.f,26.f,24.f);}
    sf::FloatRect moveHistoryDownRect() const {return sf::FloatRect(rightColumnCenteredLeft(337.f)+337.f-28.f,276.f,26.f,24.f);}
    void scrollMoveHistory(int deltaRows){
        const int totalRows=int((game.moves.size()+1)/2);
        const int maxOffset=std::max(0,totalRows-6);
        historyScrollOffset_=std::clamp(historyScrollOffset_+deltaRows,0,maxOffset);
    }
    void handleMouseWheel(float delta,int x,int y){
        if(screen!=Match||showPreGameGuide_||showExitConfirmModal_)return;
        const sf::Vector2f point=window.mapPixelToCoords({x,y});
        if(moveHistoryBoxRect().contains(point))scrollMoveHistory(delta>0.f?1:-1);
    }
    void setEffectsVolume(int value){
        effectsVolume_=std::clamp(value,0,100);
        effectsEnabled=effectsVolume_>0;
        updateAudio();saveSettings();
        if(effectsEnabled){sound.stop();sound.setBuffer(clickBuffer);sound.setVolume(float(effectsVolume_));sound.play();}
    }
    void adjustEffectsVolume(int delta){setEffectsVolume(effectsVolume_+delta);}
    void setMusicVolume(int value){
        musicVolume_=std::clamp(value,0,100);
        musicEnabled=musicVolume_>0;
        updateAudio();saveSettings();
    }
    void adjustMusicVolume(int delta){setMusicVolume(musicVolume_+delta);}
    bool isHoveringInteractive() const {
        const float mx=static_cast<float>(mousePos.x),my=static_cast<float>(mousePos.y);
        auto inRect=[&](float x,float y,float w,float h){return mx>=x&&my>=y&&mx<x+w&&my<y+h;};
        if(showPreGameGuide_)return preGameStartButtonRect().contains(mx,my)||preGameBackButtonRect().contains(mx,my);
        if(showExitConfirmModal_)return exitSaveButtonRect().contains(mx,my)||exitSkipButtonRect().contains(mx,my)||exitCancelButtonRect().contains(mx,my);
        if(screen==Startup){
            return topAboutRect().contains(mx,my)||topLanguageRect().contains(mx,my)||topExitRect().contains(mx,my)
                ||inRect(350,760,240,64)||inRect(660,760,240,64);
        }
        if(screen==Menu){
            if(topAboutRect().contains(mx,my)||topLanguageRect().contains(mx,my)||topExitRect().contains(mx,my))return true;
            if(inRect(423,310,195,66)||inRect(633,310,195,66)||inRect(412,567,410,68)
                ||inRect(412,653,198,65)||inRect(624,653,198,65)||inRect(412,736,196,62)||inRect(626,736,196,62))return true;
            if(menuMode==0)for(int i=0;i<3;++i)if(inRect(405.f+i*143.f,450.f,135.f,58.f))return true;
            return false;
        }
        if(screen==Setup){
            if(allowModeSelectInMatchDetails_&&(inRect(363,194,250,58)||inRect(633,194,250,58)))return true;
            if(allowModeSelectInMatchDetails_&&menuMode==0&&(inRect(390,262,150,50)||inRect(550,262,150,50)||inRect(710,262,150,50)))return true;
            if(inRect(363,setupFieldY(0)+30.f,520,65)||(menuMode==1&&inRect(363,setupFieldY(1)+30.f,520,65))||inRect(363,setupFieldY(2)+30.f,520,65))return true;
            return inRect(390,setupButtonsY(),210,60)||inRect(650,setupButtonsY(),210,60);
        }
        if(screen==PuzzleSelect){
            for(int i=0;i<5;++i)if(puzzleCardRect(i).contains(mx,my))return true;
            return (selectedPuzzle_>=0&&puzzleStartRect().contains(mx,my))||puzzleBackRect().contains(mx,my);
        }
        if(screen==Settings){
            return inRect(685,247,48,62)||inRect(737,247,106,62)||inRect(847,247,48,62)
                ||inRect(685,345,48,62)||inRect(737,345,106,62)||inRect(847,345,48,62)
                ||inRect(685,443,210,62)||inRect(685,541,210,62)||inRect(495,691.5f,260,58);
        }
        if(screen==Help)return helpBackButtonRect().contains(mx,my);
        if(screen==About)return aboutBackButtonRect().contains(mx,my);
        if(screen==History){
            const float rowStart=245.f+(770.f-(190.f*3.f+14.f*2.f))/2.f;
            if(inRect(rowStart,758,190,66)||inRect(rowStart+190.f+14.f,758,190,66)||inRect(rowStart+2.f*(190.f+14.f),758,190,66))return true;
            const float pagerStart=245.f+(770.f-(54.f+14.f+72.f+14.f+54.f))/2.f;
            if(inRect(pagerStart,688,54,48)||inRect(pagerStart+54.f+14.f+72.f+14.f,688,54,48))return true;
            for(int i=0;i<6;++i){int idx=historyPage*6+i;if(idx<int(historyFiles.size())&&inRect(310,225+i*71.f,640,58))return true;}
            return false;
        }
        if(screen==Result)return resultReplayRect().contains(mx,my)||resultMenuRect().contains(mx,my);
        if(screen==Match){
            if(matchFlipRect().contains(mx,my)||matchResignRect().contains(mx,my)||matchSaveRect().contains(mx,my)||matchMenuRect().contains(mx,my))return true;
            if(int((game.moves.size()+1)/2)>6&&(moveHistoryUpRect().contains(mx,my)||moveHistoryDownRect().contains(mx,my)))return true;
            if(game.state==Game::Playing&&!isAnimatingMove_&&!(game.mode==Game::HumanVsAI&&game.turn!=Piece::Red)){
                const int viewCol=int(std::round((mx-bx-ox)/step)),viewRow=int(std::round((my-by-oy)/step));
                if(game.board.inBounds(viewRow,viewCol)){
                    const float px=bx+ox+viewCol*step,py=by+oy+viewRow*step;
                    if(std::abs(mx-px)<=36.f&&std::abs(my-py)<=36.f){
                        const auto b=viewToBoard(viewRow,viewCol);
                        if(game.board.get(b.first,b.second).side==game.turn)return true;
                        for(const Move& m:options)if(m.tr==b.first&&m.tc==b.second)return true;
                    }
                }
            }
        }
        return false;
    }
    void updateCursor(){
        if(!cursorsLoaded_)return;
        const bool wantHand=isHoveringInteractive();
        if(wantHand!=isHandCursor_){
            isHandCursor_=wantHand;
            window.setMouseCursor(isHandCursor_?handCursor_:arrowCursor_);
        }
    }
    sf::FloatRect exitConfirmPanelRect() const {
        const sf::Vector2f center=window.getView().getCenter();
        return sf::FloatRect(center.x-375.f,center.y-160.f,750.f,320.f);
    }
    sf::FloatRect exitModalButtonRect(int index) const {
        const sf::FloatRect panel=exitConfirmPanelRect();
        return sf::FloatRect(panel.left+54.f+index*214.f,panel.top+226.f,202.f,58.f);
    }
    sf::FloatRect exitSaveButtonRect() const {return exitModalButtonRect(0);}
    sf::FloatRect exitSkipButtonRect() const {return exitModalButtonRect(1);}
    sf::FloatRect exitCancelButtonRect() const {return exitModalButtonRect(2);}
    sf::FloatRect preGameGuidePanelRect() const {
        const sf::Vector2f center=window.getView().getCenter();
        return sf::FloatRect(center.x-430.f,center.y-320.f,860.f,640.f);
    }
    sf::FloatRect preGameStartButtonRect() const {
        const sf::FloatRect p=preGameGuidePanelRect();
        return sf::FloatRect(p.left+165.f,p.top+542.f,250.f,60.f);
    }
    sf::FloatRect preGameBackButtonRect() const {
        const sf::FloatRect p=preGameGuidePanelRect();
        return sf::FloatRect(p.left+445.f,p.top+542.f,250.f,60.f);
    }
    sf::FloatRect resultReplayRect() const {return sf::FloatRect(365.f,666.f,230.f,58.f);}
    sf::FloatRect resultMenuRect() const {return sf::FloatRect(655.f,666.f,230.f,58.f);}
    sf::FloatRect resultPanelRect() const {return sf::FloatRect(235.f,190.f,780.f,560.f);}
    sf::FloatRect topAboutRect() const {return sf::FloatRect(835.f,36.f,135.f,48.f);}
    sf::FloatRect topLanguageRect() const {return sf::FloatRect(980.f,36.f,90.f,48.f);}
    sf::FloatRect topExitRect() const {return sf::FloatRect(1080.f,36.f,130.f,48.f);}
    std::wstring displayMove(const Move& move,const Piece& piece)const{
        const wchar_t* names[]={L"?",L"Tg",L"S",L"T",L"M",L"X",L"P",L"B"};
        const int from=piece.side==Piece::Red?9-move.fc:move.fc+1;
        const int to=piece.side==Piece::Red?9-move.tc:move.tc+1;
        const bool horizontal=move.fr==move.tr;
        const bool forward=piece.side==Piece::Red?move.tr<move.fr:move.tr>move.fr;
        const wchar_t direction=horizontal?L'-':(forward?L'.':L'/');
        const bool diagonal=piece.type==Piece::Horse||piece.type==Piece::Elephant||piece.type==Piece::Advisor;
        const int value=(diagonal||horizontal)?to:std::abs(move.tr-move.fr);
        return std::wstring(names[piece.type])+std::to_wstring(from)+direction+std::to_wstring(value);
    }
    void drawBackdrop(){
        const sf::Texture& texture=screen==Startup?startupBackground:(backgroundTwoSelected?backgroundTwo:backgroundOne);
        sf::Sprite bg(texture);
        if(texture.getSize().x>0){const float scale=std::max(1250.f/texture.getSize().x,940.f/texture.getSize().y);bg.setScale(scale,scale);bg.setPosition((1250.f-texture.getSize().x*scale)/2.f,(940.f-texture.getSize().y*scale)/2.f);window.draw(bg);}
        else rect(0,0,1250,940,sf::Color(25,140,210));
    }
    void panel(float x,float y,float w,float h){
        rect(x+7,y+7,w,h,sf::Color(79,48,24,110));
        rect(x,y,w,h,sf::Color(234,210,172,245));
        rect(x,y,w,5,sf::Color(122,75,38));rect(x,y+h-5,w,5,sf::Color(122,75,38));
        rect(x,y,5,h,sf::Color(122,75,38));rect(x+w-5,y,5,h,sf::Color(122,75,38));
    }
    void updateAudio(){
        // sf::Sound (SFX) and sf::Music (BGM) are independent sources.
        // Muting music must NEVER mute the effects channel.
        effectsEnabled=effectsVolume_>0;
        musicEnabled=musicVolume_>0;
        bgMusic.setVolume(musicEnabled?float(musicVolume_):0.f);
        sound.setVolume(effectsEnabled?float(effectsVolume_):0.f);
        if(musicEnabled && bgMusic.getStatus()!=sf::Music::Playing)bgMusic.play();
        if(!musicEnabled && bgMusic.getStatus()==sf::Music::Playing)bgMusic.pause();
    }
    void saveSettings(){
        std::filesystem::create_directories(saveDirectory());
        std::ofstream f(saveDirectory() / "settings.txt");
        int puzzleMask=0;
        for(int i=0;i<5;++i)if(puzzleCompleted_[i])puzzleMask|=(1<<i);
        if(f)f<<english<<' '<<musicEnabled<<' '<<effectsEnabled<<' '<<difficulty<<' '<<menuMode<<' '<<backgroundTwoSelected<<' '<<effectsVolume_<<' '<<musicVolume_<<' '<<puzzleMask<<'\n';
    }
    void loadSettings(){
        std::ifstream f(saveDirectory() / "settings.txt");
        if(f&&(f>>english>>musicEnabled>>effectsEnabled>>difficulty>>menuMode>>backgroundTwoSelected)){
            int savedEffectsVol=-1,savedMusicVol=-1,puzzleMask=0;
            if(f>>savedEffectsVol>>savedMusicVol){
                effectsVolume_=std::clamp(savedEffectsVol,0,100);
                musicVolume_=std::clamp(savedMusicVol,0,100);
            }else{
                effectsVolume_=effectsEnabled?75:0;
                musicVolume_=musicEnabled?25:0;
            }
            if(f>>puzzleMask){
                for(int i=0;i<5;++i)puzzleCompleted_[i]=(puzzleMask&(1<<i))!=0;
            }
        }
        difficulty=std::clamp(difficulty,0,2);menuMode=std::clamp(menuMode,0,1);
        effectsEnabled=effectsVolume_>0;musicEnabled=musicVolume_>0;
    }
    void drawVolumeControl(float y,int volume){
        woodButton(L"-",685.f,y,48.f,62.f,28);
        const std::wstring centerLabel=volume==0?tr(L"T\u1EAET",L"OFF"):(std::to_wstring(volume)+L"%");
        woodButton(centerLabel,737.f,y,106.f,62.f,23);
        const float barX=749.f,barY=y+49.f,barW=82.f,barH=6.f;
        rect(barX,barY,barW,barH,sf::Color(110,64,30,120));
        if(volume>0)rect(barX,barY,barW*(float(volume)/100.f),barH,sf::Color(166,44,33));
        woodButton(L"+",847.f,y,48.f,62.f,28);
    }
    void drawSettings(){
        constexpr float panelX=322.5f,panelY=162.5f,panelWidth=605.f,panelHeight=615.f;
        panel(panelX,panelY,panelWidth,panelHeight);
        text(tr(L"C\u00C0I \u0110\u1EB6T",L"SETTINGS"),625,panelY+25.f,38,sf::Color(110,30,20),true);
        leftCenteredText(tr(L"\u00C2M THANH",L"SOUND"),360,278.5f,25);
        drawVolumeControl(247.f,effectsVolume_);
        leftCenteredText(tr(L"NH\u1EA0C N\u1EC0N",L"MUSIC"),360,376.5f,25);
        drawVolumeControl(345.f,musicVolume_);
        leftCenteredText(tr(L"NG\u00D4N NG\u1EEE",L"LANGUAGE"),360,474.5f,25);
        woodButton(english?L"ENGLISH":L"TI\u1EBENG VI\u1EC6T",685,443,210,62);
        leftCenteredText(tr(L"H\u00CCNH N\u1EC0N",L"BACKGROUND"),360,572.5f,25);
        woodButton(backgroundTwoSelected?tr(L"N\u1EC0N 2",L"BACKGROUND 2"):tr(L"N\u1EC0N 1",L"BACKGROUND 1"),685,541,210,62);
        woodButton(tr(L"QUAY L\u1EA0I",L"BACK"),495,691.5f,260,58,25);
    }
    void drawStartup(){
        woodButton(tr(L"TH\u00D4NG TIN",L"ABOUT"),topAboutRect().left,topAboutRect().top,topAboutRect().width,topAboutRect().height,21);
        woodButton(english?L"VI":L"EN",topLanguageRect().left,topLanguageRect().top,topLanguageRect().width,topLanguageRect().height,21);
        woodButton(tr(L"THO\u00C1T",L"EXIT"),topExitRect().left,topExitRect().top,topExitRect().width,topExitRect().height,21);
        constexpr float y=760.f,w=240.f,h=64.f;
        const float readyX=350.f,menuX=660.f;
        coloredButton(tr(L"S\u1EB4N S\u00C0NG",L"READY"),readyX,y,w,h,sf::Color(166,44,33),27);
        woodButton(tr(L"MENU CH\u00CDNH",L"MAIN MENU"),menuX,y,w,h,27);
    }
    void drawMenu(){
        woodButton(tr(L"TH\u00D4NG TIN",L"ABOUT"),topAboutRect().left,topAboutRect().top,topAboutRect().width,topAboutRect().height,21);
        woodButton(english?L"VI":L"EN",topLanguageRect().left,topLanguageRect().top,topLanguageRect().width,topLanguageRect().height,21);
        woodButton(tr(L"THO\u00C1T",L"EXIT"),topExitRect().left,topExitRect().top,topExitRect().width,topExitRect().height,21);
        panel(326,166,600,672);
        centeredText(tr(L"CHẾ ĐỘ CHƠI",L"GAME MODE"),626,222,38,sf::Color(110,30,20));
        button(tr(L"ĐẤU MÁY",L"VS BOT"),423,310,195,66,menuMode==0);
        button(tr(L"2 NGƯỜI",L"2 PLAYERS"),633,310,195,66,menuMode==1);
        text(tr(L"ĐỘ KHÓ",L"DIFFICULTY"),625,412,28,sf::Color(110,30,20),true);
        // Luon hien thi nut do kho mau xanh, ke ca khi choi 2 nguoi.
        // Xu ly click chi cho phep thay doi do kho khi dau may.
        if(menuMode==0)difficultyButton(tr(L"DỄ",L"EASY"),405,450,135,58,difficulty==0);else disabledButton(tr(L"DỄ",L"EASY"),405,450,135,58);
        if(menuMode==0)difficultyButton(tr(L"VỪA",L"MEDIUM"),548,450,135,58,difficulty==1);else disabledButton(tr(L"VỪA",L"MEDIUM"),548,450,135,58);
        if(menuMode==0)difficultyButton(tr(L"KHÓ",L"HARD"),691,450,135,58,difficulty==2);else disabledButton(tr(L"KHÓ",L"HARD"),691,450,135,58);
        text(tr(L"Chỉ áp dụng khi đấu máy",L"Only for VS BOT"),625,516,20,sf::Color(36,20,9),true);
        button(tr(L"VÁN MỚI",L"NEW GAME"),412,567,410,68);
        button(tr(L"TẢI VÁN CŨ",L"LOAD GAME"),412,653,198,65);
        button(tr(L"CỜ THẾ",L"PUZZLES"),624,653,198,65);
        button(tr(L"HƯỚNG DẪN",L"HOW TO PLAY"),412,736,196,62);
        button(tr(L"CÀI ĐẶT",L"SETTINGS"),626,736,196,62);
    }
    void drawPuzzleSelect(){
        panel(245,100,760,740);
        text(tr(L"CỜ THẾ",L"ENDGAME PUZZLES"),625,132,38,sf::Color(110,30,20),true);
        text(tr(L"Chọn một thế cờ để bắt đầu",L"Choose a puzzle to begin"),625,184,21,sf::Color(36,20,9),true);
        for(int i=0;i<5;++i){
            const auto row=puzzleCardRect(i);const bool active=i==selectedPuzzle_;
            rect(row.left+3.f,row.top+4.f,row.width,row.height,sf::Color(79,48,24,100));
            rect(row.left,row.top,row.width,row.height,active?sf::Color(223,178,120):sf::Color(246,230,203));
            const sf::Color border=active?sf::Color(166,44,33):sf::Color(110,64,30);const float thick=active?4.f:2.f;
            rect(row.left,row.top,row.width,thick,border);rect(row.left,row.top+row.height-thick,row.width,thick,border);
            rect(row.left,row.top,thick,row.height,border);rect(row.left+row.width-thick,row.top,thick,row.height,border);
            const auto& info=puzzleInfo(i);
            text(std::to_wstring(i+1)+L". "+tr(info.vi,info.en),row.left+20.f,row.top+7.f,24,sf::Color(36,20,9));
            text(puzzleDifficultyName(i)+L"  •  "+puzzleGoal(i),row.left+20.f,row.top+40.f,18,sf::Color(90,54,26));
            if(puzzleCompleted_[i]){
                const float badgeW=126.f,badgeH=34.f,badgeX=row.left+row.width-badgeW-18.f,badgeY=row.top+(row.height-badgeH)/2.f;
                rect(badgeX,badgeY,badgeW,badgeH,sf::Color(46,125,65));
                rect(badgeX+2.f,badgeY+2.f,badgeW-4.f,badgeH-4.f,sf::Color(62,150,82));
                drawCircle(badgeX+18.f,badgeY+badgeH/2.f,9.f,sf::Color(246,230,203),sf::Color::Transparent,0.f);
                sf::RectangleShape tick1(sf::Vector2f(5.f,2.2f));
                tick1.setFillColor(sf::Color(46,125,65));tick1.setPosition(badgeX+13.5f,badgeY+badgeH/2.f-0.5f);tick1.setRotation(45.f);window.draw(tick1);
                sf::RectangleShape tick2(sf::Vector2f(9.f,2.2f));
                tick2.setFillColor(sf::Color(46,125,65));tick2.setPosition(badgeX+16.f,badgeY+badgeH/2.f+2.5f);tick2.setRotation(-48.f);window.draw(tick2);
                fittedCenteredText(tr(L"ĐÃ GIẢI",L"SOLVED"),badgeX+76.f,badgeY+badgeH/2.f,84.f,17,sf::Color(247,232,206));
            }
        }
        const auto start=puzzleStartRect(),back=puzzleBackRect();
        coloredButton(tr(L"BẮT ĐẦU",L"START"),start.left,start.top,start.width,start.height,sf::Color(166,44,33),23);
        woodButton(tr(L"QUAY LẠI",L"BACK"),back.left,back.top,back.width,back.height,23);
    }
    void drawSetup(){
        const float panelTop=allowModeSelectInMatchDetails_?110.f:160.f;
        const float panelHeight=allowModeSelectInMatchDetails_?720.f:620.f;
        panel(310,panelTop,630,panelHeight);
        text(tr(L"TH\u00D4NG TIN V\u00C1N \u0110\u1EA4U",L"MATCH DETAILS"),625,panelTop+(allowModeSelectInMatchDetails_?22.f:17.f),38,sf::Color(110,30,20),true);
        if(allowModeSelectInMatchDetails_){
            button(tr(L"\u0110\u1EA4U M\u00C1Y",L"VS BOT"),363,194,250,58,menuMode==0);
            button(tr(L"2 NG\u01AF\u1EDCI",L"2 PLAYERS"),633,194,250,58,menuMode==1);
            const std::wstring difficulties[3]={tr(L"D\u1EC4",L"EASY"),tr(L"V\u1EEAA",L"MEDIUM"),tr(L"KH\u00D3",L"HARD")};
            const float difficultyX[3]={390.f,550.f,710.f};
            for(int i=0;i<3;++i){
                if(menuMode==0)difficultyButton(difficulties[i],difficultyX[i],262,150,50,difficulty==i);
                else disabledButton(difficulties[i],difficultyX[i],262,150,50);
            }
        }else{
            std::wstring modeSummary;
            if(menuMode==0){
                const std::wstring difficultyName=difficulty==0?tr(L"D\u1EC5",L"Easy"):difficulty==1?tr(L"V\u1EEAa",L"Medium"):tr(L"Kh\u00F3",L"Hard");
                modeSummary=tr(L"\u0110\u1EA5u m\u00E1y",L"VS BOT")+L" \u2022 "+difficultyName;
            }else modeSummary=tr(L"2 ng\u01B0\u1EDDi",L"2 Players");
            text(modeSummary,625,panelTop+64.f,20,sf::Color(110,75,45),true);
        }
        const std::wstring captions[3]={tr(L"T\u00CAN QU\u00C2N \u0110\u1ECE",L"RED PLAYER"),tr(L"T\u00CAN QU\u00C2N \u0110EN",L"BLACK PLAYER"),tr(L"T\u00CAN V\u00C1N L\u01AFU",L"SAVE NAME")};
        for(int i=0;i<3;++i){
            const float y=setupFieldY(i);const bool locked=i==1&&menuMode==0;
            text(captions[i],364,y,21,sf::Color(36,20,9));
            rect(363,y+30,520,65,sf::Color(246,230,203));
            rect(363,y+30,520,2,sf::Color(122,75,38));
            if(editField==i&&!locked)rect(363,y+30,520,3,sf::Color(122,32,24));
            std::wstring val=entry[i];if(locked)val=tr(L"M\u00C1Y",L"BOT");
            if(val.empty())text(tr(L"Nh\u1EADp t\u00EAn...",L"Enter name..."),382,y+46,20,sf::Color(110,90,70));
            else text(val,382,y+46,21,sf::Color(36,20,9));
        }
        const float hintY=allowModeSelectInMatchDetails_?672.f:610.f;
        if(!setupError.empty())text(setupError,625,hintY,20,sf::Color(166,44,33),true);
        else text(tr(L"Nh\u1EA5n v\u00E0o \u00F4 \u0111\u1EC3 nh\u1EADp t\u00EAn",L"Click a field to enter a name"),625,hintY,20,sf::Color(36,20,9),true);
        coloredButton(tr(L"B\u1EAET \u0110\u1EA6U",L"START"),390,setupButtonsY(),210,60,sf::Color(166,44,33));
        button(tr(L"QUAY L\u1EA0I",L"BACK"),650,setupButtonsY(),210,60);
    }
    std::vector<std::wstring> helpLines(bool useEnglish) const {
        const std::vector<std::wstring> vi={L"CHỌN QUÂN",L"Click vào một quân hoặc WASD + Enter để chọn.",L"Các vị trí sáng là nước đi hợp lệ. Click ô đích để đi.",L"LUẬT CƠ BẢN",L"Tướng đi một ô trong cung. Sĩ đi chéo một ô trong cung.",L"Tượng đi chéo hai ô, không qua sông và không bị chặn mắt.",L"Mã đi chữ L (có thể bị cản chân). Xe đi ngang hoặc dọc.",L"Pháo ăn quân khi có đúng một quân làm ngòi.",L"Tốt tiến một ô; qua sông có thể đi ngang, không lùi.",L"LƯU VÀ THAO TÁC",L"F5: Lưu nhanh. ESC: Menu. H: Hướng dẫn."};
        const std::vector<std::wstring> en={L"SELECT A PIECE",L"Click a piece or use WASD + Enter to select.",L"Highlighted intersections are legal moves. Click to move.",L"BASIC RULES",L"General: one step inside palace. Advisor: diagonal in palace.",L"Elephant: two diagonally, cannot cross river or jump eyes.",L"Horse: L-shape, can be blocked. Rook: straight lines.",L"Cannon captures by jumping exactly one screen piece.",L"Soldier advances; can go sideways after the river.",L"SAVES AND CONTROLS",L"F5: quick save. ESC: menu. H: help."};
        return useEnglish?en:vi;
    }
    bool helpHeading(size_t i) const {return i==0||i==3||i==9;}
    sf::FloatRect helpPanelRect() const {
        float widest=0.f;
        for(bool useEnglish:{false,true}){
            const auto lines=helpLines(useEnglish);
            for(size_t i=0;i<lines.size();++i){
                const unsigned size=helpHeading(i)?28u:21u;
                sf::Text measured(lines[i],font,size);
                widest=std::max(widest,measured.getLocalBounds().width);
            }
        }
        constexpr float horizontalInset=52.f,height=574.f;
        const float width=std::clamp(widest+horizontalInset*2.f,680.f,920.f);
        return sf::FloatRect((1250.f-width)/2.f,(940.f-height)/2.f,width,height);
    }
    sf::FloatRect helpBackButtonRect() const {
        const sf::FloatRect bounds=helpPanelRect();
        constexpr float width=260.f,height=58.f,bottomInset=28.f;
        return sf::FloatRect(bounds.left+(bounds.width-width)/2.f,
                             bounds.top+bounds.height-bottomInset-height,width,height);
    }
    void drawHelp(){
        const sf::FloatRect bounds=helpPanelRect();
        const auto lines=helpLines(english);
        panel(bounds.left,bounds.top,bounds.width,bounds.height);
        text(tr(L"HƯỚNG DẪN",L"HOW TO PLAY"),bounds.left+bounds.width/2.f,bounds.top+25.f,38,sf::Color(110,30,20),true);
        const float x=bounds.left+52.f;
        const float y=bounds.top;
        const float positions[11]={74.f,112.f,146.f,184.f,222.f,256.f,290.f,324.f,358.f,396.f,434.f};
        for(size_t i=0;i<lines.size();++i)
            text(lines[i],x,y+positions[i],helpHeading(i)?28:21,helpHeading(i)?sf::Color(110,30,20):sf::Color(36,20,9));
        const sf::FloatRect back=helpBackButtonRect();
        woodButton(tr(L"QUAY LẠI",L"BACK"),back.left,back.top,back.width,back.height);
    }
    std::vector<std::wstring> aboutLines() const {
        return {
            tr(L"Trường: Đại Học Khoa Học Tự Nhiên, ĐHQG-HCM",L"University: University of Science, VNU-HCM"),
            tr(L"Khoa: Khoa học Liên Ngành",L"Faculty: Interdisciplinary Science"),
            tr(L"Giáo viên hướng dẫn: TS. Trương Toàn Thịnh",L"Instructor: Dr. Trương Toàn Thịnh"),
            tr(L"Đồ án môn: Phương pháp lập trình hướng đối tượng 2",L"Course: Object-Oriented Programming Methods 2"),
            tr(L"Đề tài: Game Cờ Tướng",L"Topic: Xiangqi Game"),
            tr(L"Danh sách thành viên:",L"Team Members:"),
            L"25310019 - Lượng Lê Na",
            L"25310032 - Nguyễn Ngọc Hương Thảo",
            L"25310036 - Đậu Hoàng Minh Thư",
            L"25310041 - Lê Hà Mỹ Tiên",
            L"25310062 - Bùi Huỳnh Nhi"
        };
    }
    sf::FloatRect aboutPanelRect() const {
        float contentWidth=0.f;
        for(const auto& line:aboutLines()){
            const unsigned size=21;
            sf::Text measured(line,font,size);
            contentWidth=std::max(contentWidth,measured.getLocalBounds().width);
        }
        const float width=std::clamp(contentWidth+100.f,680.f,1100.f);
        constexpr float height=620.f;
        return sf::FloatRect((1250.f-width)/2.f,(940.f-height)/2.f,width,height);
    }
    sf::FloatRect aboutBackButtonRect() const {
        const sf::FloatRect bounds=aboutPanelRect();
        constexpr float width=260.f,height=58.f,bottomInset=30.f;
        return sf::FloatRect(bounds.left+(bounds.width-width)/2.f,
                             bounds.top+bounds.height-bottomInset-height,width,height);
    }
    void drawAbout(){
        const sf::FloatRect bounds=aboutPanelRect();
        const auto lines=aboutLines();
        panel(bounds.left,bounds.top,bounds.width,bounds.height);
        text(tr(L"THÔNG TIN",L"ABOUT"),625,bounds.top+30.f,38,sf::Color(110,30,20),true);
        const float contentX=bounds.left+50.f;
        for(size_t i=0;i<5;++i)
            text(lines[i],contentX,bounds.top+84.f+38.f*float(i),21,sf::Color(36,20,9));
        text(lines[5],contentX,bounds.top+276.f,28,sf::Color(110,30,20));
        for(size_t i=0;i<5;++i)
            text(lines[6+i],contentX,bounds.top+320.f+38.f*float(i),21,sf::Color(36,20,9));
        const sf::FloatRect back=aboutBackButtonRect();
        woodButton(tr(L"QUAY LẠI",L"BACK"),back.left,back.top,back.width,back.height);
    }
    void drawHistory(){
        panel(245,108,770,740);
        text(tr(L"TẢI VÁN CŨ",L"LOAD GAME"),625,138,38,sf::Color(110,30,20),true);
        if(historyFiles.empty())text(tr(L"Chưa có ván đấu nào được lưu",L"No saved games yet"),625,350,21,sf::Color(36,20,9),true);
        for(int i=0;i<6;++i){int idx=historyPage*6+i;if(idx>=int(historyFiles.size()))break;
            std::string raw=std::filesystem::path(historyFiles[idx]).stem().string();
            std::wstring label(raw.begin(),raw.end());
            if(raw=="last_game")label=tr(L"Ván đang chơi (tự lưu)",L"Latest autosave");
            else {Game preview;if(preview.load(historyFiles[idx]))label=wide(preview.saveLabel)+L"  ("+wide(preview.redName)+L" - "+wide(preview.blackName)+L")";}
            button(label,310,225+i*71,640,58,idx==selectedSave);
        }
        const float pagerStart=245.f+(770.f-(54.f+14.f+72.f+14.f+54.f))/2.f;
        button(L"<",pagerStart,688,54,48);
        text(std::to_wstring(historyPage+1),pagerStart+54.f+14.f+36.f,700,21,sf::Color(36,20,9),true);
        button(L">",pagerStart+54.f+14.f+72.f+14.f,688,54,48);
        const float rowStart=245.f+(770.f-(190.f*3.f+14.f*2.f))/2.f;
        button(tr(L"TẢI VÁN",L"LOAD"),rowStart,758,190,66);
        coloredButton(tr(L"XÓA VÁN",L"DELETE"),rowStart+190.f+14.f,758,190,66,sf::Color(166,44,33));
        button(tr(L"QUAY LẠI",L"BACK"),rowStart+2.f*(190.f+14.f),758,190,66);
    }
    void drawResult(){
        rect(0,0,1250,940,sf::Color(0,0,0,130));
        const sf::FloatRect bounds=resultPanelRect();
        panel(bounds.left,bounds.top,bounds.width,bounds.height);
        if(puzzleMode_){
            const std::wstring title=puzzleSolved_?tr(L"GIẢI THẾ THÀNH CÔNG!",L"PUZZLE SOLVED!"):tr(L"CHƯA GIẢI ĐƯỢC!",L"PUZZLE FAILED!");
            fittedCenteredText(title,bounds.left+bounds.width/2.f,bounds.top+60.f,bounds.width-70.f,36,sf::Color(110,30,20));
            fittedCenteredText(tr(puzzleInfo(selectedPuzzle_).vi,puzzleInfo(selectedPuzzle_).en),bounds.left+bounds.width/2.f,bounds.top+143.f,bounds.width-80.f,27,sf::Color(36,20,9));
            if(!resultReason.empty())fittedCenteredText(resultReason,bounds.left+bounds.width/2.f,bounds.top+218.f,bounds.width-80.f,24,sf::Color(36,20,9));
            else fittedCenteredText(tr(L"Chiếu bí sau ",L"Checkmate in ")+std::to_wstring(puzzleRedMoves_)+tr(L" nước",L" moves"),bounds.left+bounds.width/2.f,bounds.top+218.f,bounds.width-80.f,24,sf::Color(36,20,9));
            const auto retry=resultReplayRect(),menu=resultMenuRect();
            const std::wstring retryLabel=puzzleSolved_?(selectedPuzzle_<4?tr(L"THẾ TIẾP THEO",L"NEXT PUZZLE"):tr(L"CHƠI LẠI",L"PLAY AGAIN")):tr(L"THỬ LẠI",L"RETRY");
            coloredButton(retryLabel,retry.left,retry.top,retry.width,retry.height,sf::Color(166,44,33),22);
            woodButton(tr(L"VỀ MENU",L"MAIN MENU"),menu.left,menu.top,menu.width,menu.height,23);
            return;
        }
        const bool redWon=game.state==Game::RedWins||game.state==Game::BlackTimeout;
        const std::wstring title=game.state==Game::Draw?tr(L"HÒA CỜ!",L"DRAW!"):
            (redWon?tr(L"QUÂN ĐỎ THẮNG!",L"RED WINS!"):tr(L"QUÂN ĐEN THẮNG!",L"BLACK WINS!"));
        const std::wstring winner=game.state==Game::Draw?tr(L"Người thắng: Không có",L"Winner: None"):
            tr(L"Người thắng: ",L"Winner: ")+wide(redWon?game.redName:game.blackName);
        fittedCenteredText(title,bounds.left+bounds.width/2.f,bounds.top+62.f,bounds.width-80.f,38,sf::Color(110,30,20));
        fittedCenteredText(winner,bounds.left+bounds.width/2.f,bounds.top+145.f,bounds.width-80.f,25,sf::Color(36,20,9));
        fittedCenteredText(tr(L"Lý do kết thúc: ",L"Reason: ")+resultReason,bounds.left+bounds.width/2.f,bounds.top+207.f,bounds.width-80.f,23,sf::Color(36,20,9));
        fittedCenteredText(tr(L"Tổng số nước đi: ",L"Total moves: ")+std::to_wstring(game.moves.size()),bounds.left+bounds.width/2.f,bounds.top+269.f,bounds.width-80.f,23,sf::Color(36,20,9));
        fittedCenteredText(tr(L"Thời gian trận đấu: ",L"Match duration: ")+durationString(matchElapsed),bounds.left+bounds.width/2.f,bounds.top+331.f,bounds.width-80.f,23,sf::Color(36,20,9));
        const auto replay=resultReplayRect(),menu=resultMenuRect();
        coloredButton(tr(L"CHƠI LẠI",L"PLAY AGAIN"),replay.left,replay.top,replay.width,replay.height,sf::Color(166,44,33),23);
        woodButton(tr(L"VỀ MENU",L"MAIN MENU"),menu.left,menu.top,menu.width,menu.height,23);
    }
    void drawCircle(float x,float y,float radius,sf::Color fill,sf::Color outline,float border){sf::CircleShape s(radius);s.setPosition(x-radius,y-radius);s.setFillColor(fill);s.setOutlineColor(outline);s.setOutlineThickness(border);window.draw(s);}
    void drawExitModalButton(const std::wstring& label,const sf::FloatRect& bounds,sf::Color fill,sf::Color hoverFill,sf::Color border,sf::Color textColor){
        const bool over=bounds.contains(static_cast<float>(mousePos.x),static_cast<float>(mousePos.y));
        rect(bounds.left,bounds.top,bounds.width,bounds.height,over?hoverFill:fill);
        rect(bounds.left,bounds.top,bounds.width,3.f,border);rect(bounds.left,bounds.top+bounds.height-3.f,bounds.width,3.f,border);
        rect(bounds.left,bounds.top,3.f,bounds.height,border);rect(bounds.left+bounds.width-3.f,bounds.top,3.f,bounds.height,border);
        fittedCenteredText(label,bounds.left+bounds.width/2.f,bounds.top+bounds.height/2.f,bounds.width-12.f,22,textColor);
    }
    void drawExitConfirmModal(){
        const sf::Vector2f topLeft=window.mapPixelToCoords({0,0});
        const sf::Vector2f bottomRight=window.mapPixelToCoords({static_cast<int>(window.getSize().x),static_cast<int>(window.getSize().y)});
        rect(topLeft.x,topLeft.y,bottomRight.x-topLeft.x,bottomRight.y-topLeft.y,sf::Color(0,0,0,130));
        const sf::FloatRect panel=exitConfirmPanelRect();
        rect(panel.left,panel.top,panel.width,panel.height,sf::Color(122,75,38));
        rect(panel.left+3.f,panel.top+3.f,panel.width-6.f,panel.height-6.f,sf::Color(234,210,172,245));
        fittedCenteredText(tr(L"THOÁT VÁN ĐẤU?",L"LEAVE MATCH?"),panel.left+panel.width/2.f,panel.top+66.f,panel.width-48.f,34,sf::Color(110,30,20));
        fittedCenteredText(tr(L"Bạn có muốn lưu ván trước khi thoát không?",L"Save current match before leaving?"),panel.left+panel.width/2.f,panel.top+142.f,panel.width-54.f,23,sf::Color(36,20,9));
        drawExitModalButton(tr(L"LƯU & THOÁT",L"SAVE & EXIT"),exitSaveButtonRect(),sf::Color(166,44,33),sf::Color(185,58,48),sf::Color(92,22,15),sf::Color(247,232,206));
        drawExitModalButton(tr(L"THOÁT",L"EXIT"),exitSkipButtonRect(),sf::Color(200,150,90),sf::Color(217,170,112),sf::Color(110,64,30),sf::Color(36,20,9));
        drawExitModalButton(tr(L"HỦY",L"CANCEL"),exitCancelButtonRect(),sf::Color(215,188,145),sf::Color(227,204,166),sf::Color(122,75,38),sf::Color(36,20,9));
    }
    void drawPreGameGuideModal(){
        const sf::Vector2f topLeft=window.mapPixelToCoords({0,0});
        const sf::Vector2f bottomRight=window.mapPixelToCoords({static_cast<int>(window.getSize().x),static_cast<int>(window.getSize().y)});
        rect(topLeft.x,topLeft.y,bottomRight.x-topLeft.x,bottomRight.y-topLeft.y,sf::Color(0,0,0,145));
        const sf::FloatRect p=preGameGuidePanelRect();
        panel(p.left,p.top,p.width,p.height);
        const float cx=p.left+p.width/2.f;
        const float contentX=p.left+48.f;
        const float maxTextWidth=p.width-96.f;
        const std::wstring title=puzzleMode_
            ?tr(L"HƯỚNG DẪN CỜ THẾ",L"PUZZLE BRIEFING")
            :tr(L"HƯỚNG DẪN TRƯỚC KHI CHƠI",L"BEFORE YOU PLAY");
        fittedCenteredText(title,cx,p.top+46.f,p.width-64.f,36,sf::Color(110,30,20));

        const float boxX=p.left+44.f,boxY=p.top+82.f,boxW=p.width-88.f,boxH=84.f;
        rect(boxX,boxY,boxW,boxH,sf::Color(158,116,75));
        rect(boxX+2.f,boxY+2.f,boxW-4.f,boxH-4.f,sf::Color(246,230,203));
        if(puzzleMode_){
            const auto& info=puzzleInfo(selectedPuzzle_);
            const std::wstring line1=tr(L"Thế cờ: ",L"Puzzle: ")+tr(info.vi,info.en);
            const std::wstring line2=tr(L"Độ khó: ",L"Difficulty: ")+puzzleDifficultyName(selectedPuzzle_)
                +L"  •  "+tr(L"Mục tiêu: ",L"Goal: ")+puzzleGoal(selectedPuzzle_);
            fittedCenteredText(line1,cx,boxY+24.f,boxW-32.f,23,sf::Color(36,20,9));
            fittedCenteredText(line2,cx,boxY+58.f,boxW-32.f,21,sf::Color(166,44,33));

            fittedLeftText(tr(L"LUẬT CHƠI CỜ THẾ",L"PUZZLE RULES"),contentX,p.top+188.f,maxTextWidth,24,sf::Color(110,30,20));
            const std::wstring moveLimitStr=std::to_wstring(info.redMoveLimit);
            fittedLeftText(tr(L"• Bạn cầm Quân Đỏ đi trước, đấu với Máy (Quân Đen).",L"• You play as Red and move first against Bot (Black)."),contentX,p.top+226.f,maxTextWidth,20,sf::Color(36,20,9));
            fittedLeftText(tr(L"• Không giới hạn thời gian, chỉ được đi tối đa ",L"• No time limit, but you only have ")+moveLimitStr+tr(L" nước của Quân Đỏ.",L" Red moves."),contentX,p.top+260.f,maxTextWidth,20,sf::Color(36,20,9));
            fittedLeftText(tr(L"• Phải chiếu bí Tướng Đen trong đúng số nước quy định, hết nước sẽ thất bại.",L"• Deliver checkmate within the move limit, running out of moves fails."),contentX,p.top+294.f,maxTextWidth,20,sf::Color(36,20,9));

            fittedLeftText(tr(L"THAO TÁC NHANH",L"QUICK CONTROLS"),contentX,p.top+346.f,maxTextWidth,24,sf::Color(110,30,20));
            fittedLeftText(tr(L"• Click chuột (hoặc WASD + Enter) để chọn và di chuyển quân cờ.",L"• Click (or WASD + Enter) to select and move pieces."),contentX,p.top+384.f,maxTextWidth,20,sf::Color(36,20,9));
            fittedLeftText(tr(L"• Bấm Thử lại để đặt lại thế cờ từ đầu  •  R: Lật bàn  •  ESC: Về Menu.",L"• Click Retry to reset the puzzle  •  R: Flip board  •  ESC: Menu."),contentX,p.top+418.f,maxTextWidth,20,sf::Color(36,20,9));
        }else{
            std::wstring modeLine;
            if(game.mode==Game::HumanVsAI){
                const std::wstring diffName=difficulty==0?tr(L"Dễ",L"Easy"):difficulty==1?tr(L"Vừa",L"Medium"):tr(L"Khó",L"Hard");
                modeLine=tr(L"Chế độ: Đấu máy (",L"Mode: VS BOT (")+diffName+L")";
            }else modeLine=tr(L"Chế độ: 2 người chơi",L"Mode: 2 Players");
            const std::wstring playersLine=tr(L"Quân Đỏ: ",L"Red: ")+wide(game.redName)+L"  •  "+tr(L"Quân Đen: ",L"Black: ")+wide(game.blackName);
            fittedCenteredText(modeLine,cx,boxY+24.f,boxW-32.f,23,sf::Color(110,30,20));
            fittedCenteredText(playersLine,cx,boxY+58.f,boxW-32.f,21,sf::Color(36,20,9));

            fittedLeftText(tr(L"CÁCH CHƠI & LUẬT VÁN ĐẤU",L"HOW TO PLAY & RULES"),contentX,p.top+188.f,maxTextWidth,24,sf::Color(110,30,20));
            fittedLeftText(tr(L"• Quân Đỏ đi trước. Click quân (hoặc WASD + Enter) để chọn, chấm xanh là ô hợp lệ.",L"• Red moves first. Click a piece (or WASD + Enter), green dots are legal moves."),contentX,p.top+226.f,maxTextWidth,20,sf::Color(36,20,9));
            fittedLeftText(tr(L"• Mỗi lượt có 02:00 (120 giây) suy nghĩ, hết giờ sẽ bị xử thua.",L"• Each turn has a 02:00 (120s) time limit, running out of time loses."),contentX,p.top+260.f,maxTextWidth,20,sf::Color(36,20,9));
            fittedLeftText(tr(L"• Thắng khi chiếu bí đối thủ. Hòa khi lặp thế 3 lần hoặc thiếu lực chiếu bí.",L"• Win by checkmate. Draw on threefold repetition or insufficient material."),contentX,p.top+294.f,maxTextWidth,20,sf::Color(36,20,9));

            fittedLeftText(tr(L"TIỆN ÍCH & PHÍM TẮT",L"CONTROLS & SHORTCUTS"),contentX,p.top+346.f,maxTextWidth,24,sf::Color(110,30,20));
            fittedLeftText(tr(L"• R / Lật bàn: Đổi góc nhìn  •  F5 / Lưu ván: Lưu tiến độ để tải lại sau.",L"• R / Flip: Rotate board  •  F5 / Save Game: Save progress to resume later."),contentX,p.top+384.f,maxTextWidth,20,sf::Color(36,20,9));
            fittedLeftText(tr(L"• H: Mở bảng luật đi các quân cờ  •  ESC: Về Menu chính.",L"• H: Open piece movement rules  •  ESC: Main Menu."),contentX,p.top+418.f,maxTextWidth,20,sf::Color(36,20,9));
        }

        rect(p.left+44.f,p.top+476.f,p.width-88.f,2.f,sf::Color(158,116,75,160));
        fittedCenteredText(tr(L"Nhấn Enter hoặc Space để bắt đầu ngay",L"Press Enter or Space to start immediately"),cx,p.top+508.f,p.width-80.f,19,sf::Color(110,75,45));

        const auto startBtn=preGameStartButtonRect();
        const auto backBtn=preGameBackButtonRect();
        const std::wstring startLabel=puzzleMode_?tr(L"BẮT ĐẦU GIẢI",L"START PUZZLE"):tr(L"BẮT ĐẦU CHƠI",L"START PLAYING");
        coloredButton(startLabel,startBtn.left,startBtn.top,startBtn.width,startBtn.height,sf::Color(166,44,33),23);
        woodButton(tr(L"QUAY LẠI",L"BACK"),backBtn.left,backBtn.top,backBtn.width,backBtn.height,23);
    }
    void drawMatch(){
        
        const sf::Texture& boardTex=boardImage;
        sf::Sprite bg(boardTex);
        bg.setScale(800.0f/boardTex.getSize().x,900.0f/boardTex.getSize().y);
        if(isBoardFlipped_){bg.setOrigin(boardTex.getSize().x/2.f,boardTex.getSize().y/2.f);bg.setPosition(bx+400.f,by+450.f);bg.setRotation(180.f);}
        else bg.setPosition(bx,by);
        window.draw(bg);
        const sf::Color topCoordColor=isBoardFlipped_?sf::Color(150,34,26):sf::Color(36,20,9);
        const sf::Color bottomCoordColor=isBoardFlipped_?sf::Color(36,20,9):sf::Color(150,34,26);
        for(int vc=0;vc<9;++vc){
            const float cx=bx+ox+vc*step;
            drawCircle(cx,by+34.f,12.f,sf::Color(246,230,203,215),sf::Color(122,75,38,165),1.5f);
            centeredText(std::to_wstring(vc+1),cx,by+33.f,16,topCoordColor);
            drawCircle(cx,by+866.f,12.f,sf::Color(246,230,203,215),sf::Color(122,75,38,165),1.5f);
            centeredText(std::to_wstring(9-vc),cx,by+865.f,16,bottomCoordColor);
        }
        if(selR>=0){
            const auto selected=boardToView(selR,selC);
            drawCircle(bx+ox+selected.second*step,by+oy+selected.first*step,35,sf::Color(100,217,180,45),sf::Color(86,232,180),3);
            for(const Move& m:options){
                if(game.board.get(m.tr,m.tc).side==Piece::None){
                    const auto target=boardToView(m.tr,m.tc);
                    drawCircle(bx+ox+target.second*step,by+oy+target.first*step,12,sf::Color(50,198,136,175),sf::Color(28,147,108,220),2);
                }
            }
        }
        const auto cursor=boardToView(cursorR,cursorC);
        drawCircle(bx+ox+cursor.second*step,by+oy+cursor.first*step,38,sf::Color::Transparent,sf::Color(46,159,232,240),3);
        for(int r=0;r<10;++r)for(int c=0;c<9;++c){
            if(isAnimatingMove_&&r==animToRow_&&c==animToCol_)continue;
            Piece p=game.board.get(r,c);if(p.side==Piece::None)continue;const auto view=boardToView(r,c);const sf::Texture& pieceTex=pieces[p.side==Piece::Red?0:1][p.type];sf::Sprite sprite(pieceTex);sprite.setScale(70.0f/pieceTex.getSize().x,70.0f/pieceTex.getSize().y);sprite.setOrigin(pieceTex.getSize().x/2.f,pieceTex.getSize().y/2.f);sprite.setPosition(bx+ox+view.second*step,by+oy+view.first*step);window.draw(sprite);
        }
        if(selR>=0){
            for(const Move& m:options){
                if(game.board.get(m.tr,m.tc).side!=Piece::None){
                    const auto target=boardToView(m.tr,m.tc);
                    drawCircle(bx+ox+target.second*step,by+oy+target.first*step,36,sf::Color(220,58,36,48),sf::Color(214,48,32,240),4);
                }
            }
        }
        if(game.hasLast){for(auto rc: {std::pair<int,int>(game.lastMove.fr,game.lastMove.fc),std::pair<int,int>(game.lastMove.tr,game.lastMove.tc)}){const auto view=boardToView(rc.first,rc.second);drawCircle(bx+ox+view.second*step,by+oy+view.first*step,35,sf::Color(226,168,59,28),sf::Color(226,168,59,150),4);}}
        if(game.state==Game::Playing&&game.board.inCheck(game.turn)){
            for(int r=0;r<10;++r)for(int c=0;c<9;++c){const Piece p=game.board.get(r,c);if(p.side==game.turn&&p.type==Piece::General){
                const auto view=boardToView(r,c);
                const auto pulse=static_cast<sf::Uint8>(105.f+75.f*(.5f+.5f*std::sin(matchElapsed*3.2f)));
                drawCircle(bx+ox+view.second*step,by+oy+view.first*step,39,sf::Color::Transparent,sf::Color(166,44,33,pulse),5);
            }}
        }
        if(isAnimatingMove_&&animPieceSide_!=Piece::None&&animPieceType_!=Piece::Empty){
            const auto from=boardToView(animFromRow_,animFromCol_),to=boardToView(animToRow_,animToCol_);
            const float progress=std::clamp(animElapsed_/std::max(animDuration_,0.001f),0.f,1.f);
            const float eased=1.f-std::pow(1.f-progress,3.f);
            const float fromX=bx+ox+from.second*step,fromY=by+oy+from.first*step;
            const float toX=bx+ox+to.second*step,toY=by+oy+to.first*step;
            const float x=fromX+(toX-fromX)*eased,y=fromY+(toY-fromY)*eased;
            sf::CircleShape shadow(29.f);shadow.setScale(1.08f,.62f);shadow.setOrigin(29.f,29.f);shadow.setFillColor(sf::Color(36,20,9,65));shadow.setPosition(x+5.f,y+9.f);window.draw(shadow);
            const sf::Texture& pieceTex=pieces[animPieceSide_==Piece::Red?0:1][animPieceType_];
            sf::Sprite movingSprite(pieceTex);movingSprite.setScale(74.2f/pieceTex.getSize().x,74.2f/pieceTex.getSize().y);movingSprite.setOrigin(pieceTex.getSize().x/2.f,pieceTex.getSize().y/2.f);movingSprite.setPosition(x,y);window.draw(movingSprite);
        }
        rect(858,18,370,906,sf::Color(122,75,38));rect(862,22,362,898,sf::Color(234,210,172));
        centeredText(tr(L"CỜ TƯỚNG",L"XIANGQI"),1043,60,38,sf::Color(36,20,9));
        auto drawPlayerCard=[&](float x,const std::wstring& playerName,Piece::Side side,bool active){
            const float y=96.f,w=160.f,h=54.f;
            const sf::Color border=active?sf::Color(166,44,33):sf::Color(158,116,75);
            rect(x,y,w,h,border);
            rect(x+(active?4.f:2.f),y+(active?4.f:2.f),w-(active?8.f:4.f),h-(active?8.f:4.f),sf::Color(246,230,203));
            drawCircle(x+17.f,y+h/2.f,6.f,side==Piece::Red?sf::Color(166,44,33):sf::Color(36,20,9),sf::Color::Transparent,0.f);
            std::wstring shown=playerName;
            const float maxWidth=124.f;
            auto renderedWidth=[&](const std::wstring& value){sf::Text measure(value,font,20);return measure.getLocalBounds().width;};
            if(renderedWidth(shown)>maxWidth){
                while(!shown.empty()&&renderedWidth(shown+L"…")>maxWidth)shown.pop_back();
                shown+=L"…";
            }
            fittedCenteredText(shown,x+29.f+maxWidth/2.f,y+h/2.f,maxWidth,20,sf::Color(36,20,9));
        };
        drawPlayerCard(878.f,wide(game.redName),Piece::Red,game.state==Game::Playing&&game.turn==Piece::Red);
        drawPlayerCard(1048.f,wide(game.blackName),Piece::Black,game.state==Game::Playing&&game.turn==Piece::Black);
        if(game.state==Game::Playing&&puzzleMode_){
            const bool lastMove=puzzleRedMoves_>=puzzleInfo(selectedPuzzle_).redMoveLimit;
            centeredText(tr(L"NƯỚC ĐI: ",L"MOVES: ")+std::to_wstring(puzzleRedMoves_)+L" / "+std::to_wstring(puzzleInfo(selectedPuzzle_).redMoveLimit),1043,180,25,lastMove?sf::Color(166,44,33):sf::Color(36,20,9));
        }else if(game.state==Game::Playing){
            const float activeClock=game.turn==Piece::Red?game.redTime:game.blackTime;
            const float ratio=std::clamp(activeClock/120.f,0.f,1.f);
            const bool lowTime=activeClock<=15.f;
            const bool midTime=activeClock<=40.f;
            sf::Color timeColor(36,20,9);
            if(lowTime){
                const auto pulse=static_cast<sf::Uint8>(145.f+110.f*(.5f+.5f*std::sin(matchElapsed*8.f)));
                timeColor=sf::Color(186,44,34,pulse);
            }
            centeredText(timeString(activeClock),1043,174,28,timeColor);
            const float barW=290.f,barH=10.f,barX=rightColumnCenteredLeft(barW),barY=196.f;
            rect(barX,barY,barW,barH,sf::Color(158,116,75));
            rect(barX+2.f,barY+2.f,barW-4.f,barH-4.f,sf::Color(246,230,203));
            const sf::Color barFill=lowTime?sf::Color(186,44,34):(midTime?sf::Color(219,146,36):sf::Color(68,156,84));
            if(ratio>0.f)rect(barX+2.f,barY+2.f,(barW-4.f)*ratio,barH-4.f,barFill);
        }
        std::wstring status;if(game.state==Game::Playing)status=game.turn==Piece::Red?tr(L"LƯỢT ĐỎ",L"RED TURN"):tr(L"LƯỢT ĐEN",L"BLACK TURN");else if(game.state==Game::RedWins)status=tr(L"ĐỎ THẮNG!",L"RED WINS!");else if(game.state==Game::BlackWins)status=tr(L"ĐEN THẮNG!",L"BLACK WINS!");else if(game.state==Game::Draw)status=tr(L"VÁN HÒA",L"DRAW");else status=tr(L"HẾT GIỜ!",L"TIME UP!");
        centeredText(status,1043,228,26,sf::Color(36,20,9));
        centeredText(tr(L"LỊCH SỬ NƯỚC ĐI",L"MOVE HISTORY"),1015,288,26,sf::Color(36,20,9));
        const float historyOuterX=rightColumnCenteredLeft(337.f),historyInnerX=rightColumnCenteredLeft(329.f);
        rect(rightColumnCenteredLeft(335.f),309,335,2,sf::Color(122,75,38));
        rect(historyOuterX,314,337,236,sf::Color(122,75,38));rect(historyInnerX,318,329,228,sf::Color(246,230,203));
        centeredText(tr(L"LƯỢT",L"NO."),914,331,20,sf::Color(36,20,9));centeredText(tr(L"ĐỎ",L"RED"),1017,331,20,sf::Color(36,20,9));centeredText(tr(L"ĐEN",L"BLACK"),1142,331,20,sf::Color(36,20,9));
        std::vector<std::wstring> moveNotation;
        moveNotation.reserve(game.moves.size());
        Board notationBoard;notationBoard.reset();
        for(const Move& move:game.moves){
            const Piece moving=notationBoard.get(move.fr,move.fc);
            if(moving.side==Piece::None)break;
            moveNotation.push_back(displayMove(move,moving));
            notationBoard.apply(move);
        }
        const int rows=int((moveNotation.size()+1)/2);
        const int maxOffset=std::max(0,rows-6);
        historyScrollOffset_=std::clamp(historyScrollOffset_,0,maxOffset);
        const int first=std::max(0,rows-6-historyScrollOffset_);
        const int last=std::min(rows,first+6);
        auto drawScrollButton=[&](const sf::FloatRect& r,bool up,bool enabled){
            const bool over=enabled&&r.contains(static_cast<float>(mousePos.x),static_cast<float>(mousePos.y));
            rect(r.left,r.top,r.width,r.height,enabled?(over?sf::Color(217,170,112):sf::Color(200,150,90)):sf::Color(216,194,159));
            const sf::Color b=enabled?sf::Color(110,64,30):sf::Color(181,156,122);
            rect(r.left,r.top,r.width,2,b);rect(r.left,r.top+r.height-2,r.width,2,b);
            rect(r.left,r.top,2,r.height,b);rect(r.left+r.width-2,r.top,2,r.height,b);
            sf::CircleShape tri(5.f,3);
            tri.setOrigin(5.f,5.f);
            tri.setPosition(r.left+r.width/2.f,r.top+r.height/2.f+(up?1.f:-1.f));
            if(!up)tri.setRotation(180.f);
            tri.setFillColor(enabled?sf::Color(36,20,9):sf::Color(156,132,102));
            window.draw(tri);
        };
        drawScrollButton(moveHistoryUpRect(),true,historyScrollOffset_<maxOffset);
        drawScrollButton(moveHistoryDownRect(),false,historyScrollOffset_>0);
        for(int r=first;r<last;++r){
            float y=354+(r-first)*30;
            rect(historyInnerX,y-2,329,28,r%2==0?sf::Color(246,230,203):sf::Color(223,194,152));
            centeredText(std::to_wstring(r+1),914,y+10,21,sf::Color(36,20,9));
            centeredText(moveNotation[2*r],1017,y+10,21,sf::Color(36,20,9));
            if(2*r+1<int(moveNotation.size()))centeredText(moveNotation[2*r+1],1142,y+10,21,sf::Color(36,20,9));
        }
        if(rows>6){
            const float trackX=historyInnerX+322.f,trackY=352.f,trackH=180.f;
            rect(trackX,trackY,5.f,trackH,sf::Color(181,156,122,150));
            const float thumbH=std::max(24.f,trackH*(6.f/float(rows)));
            const float ratio=maxOffset>0?(1.f-float(historyScrollOffset_)/float(maxOffset)):1.f;
            const float thumbY=trackY+(trackH-thumbH)*ratio;
            rect(trackX,thumbY,5.f,thumbH,sf::Color(122,75,38,220));
        }
        if(game.state==Game::Playing&&game.board.inCheck(game.turn)){
            const float bannerX=rightColumnCenteredLeft(330.f);
            rect(bannerX,554,330,40,sf::Color(92,22,15));rect(bannerX+4.f,558,322,32,sf::Color(166,44,33));
            centeredText(tr(L"CHIẾU TƯỚNG!",L"CHECK!"),858.f+370.f/2.f,574,23,sf::Color(247,232,206));
        }
        const auto flip=matchFlipRect();
        woodButton(tr(L"LẬT BÀN",L"FLIP"),flip.left,flip.top,flip.width,flip.height,23);
        const auto resign=matchResignRect();
        woodButton(tr(L"ĐẦU HÀNG",L"RESIGN"),resign.left,resign.top,resign.width,resign.height,23);
        const auto save=matchSaveRect(),menu=matchMenuRect();
        woodButton(puzzleMode_?tr(L"THỬ LẠI",L"RETRY"):tr(L"LƯU VÁN",L"SAVE GAME"),save.left,save.top,save.width,save.height,23);
        woodButton(tr(L"VỀ MENU",L"MAIN MENU"),menu.left,menu.top,menu.width,menu.height,23);
        centeredText(tr(L"R: Lật bàn • F5: Lưu ván • ESC: Menu",L"R: Flip • F5: Save • ESC: Menu"),858.f+370.f/2.f,898,17,sf::Color(90,54,26));
        if(!saveNotice.empty()&&noticeClock.getElapsedTime().asSeconds()<3.5f){
            const bool inCheckNow=game.state==Game::Playing&&game.board.inCheck(game.turn);
            const float noticeX=rightColumnCenteredLeft(330.f);
            const float noticeY=inCheckNow?597.f:568.f;
            const float noticeWidth=330.f;
            const float noticeHeight=inCheckNow?30.f:42.f;
            const sf::Color borderColor=saveNoticeError?sf::Color(102,22,16):sf::Color(27,86,45);
            const sf::Color noticeFill=saveNoticeError?sf::Color(178,42,34):sf::Color(46,138,72);
            rect(noticeX+2.f,noticeY+3.f,noticeWidth,noticeHeight,sf::Color(79,48,24,90));
            rect(noticeX,noticeY,noticeWidth,noticeHeight,borderColor);
            rect(noticeX+3.f,noticeY+3.f,noticeWidth-6.f,noticeHeight-6.f,noticeFill);
            fittedCenteredText(saveNotice,noticeX+noticeWidth/2.f,noticeY+noticeHeight/2.f,noticeWidth-20.f,inCheckNow?19:22,sf::Color(255,250,238));
        }
        if(showPreGameGuide_)drawPreGameGuideModal();
        else if(showExitConfirmModal_)drawExitConfirmModal();

    }
};
int runApplication(){try{Application app;app.run();}catch(const std::exception& ex){std::cerr<<"Loi: "<<ex.what()<<'\n';return 1;}return 0;}
