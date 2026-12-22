#include <SFML/Graphics.hpp>
#include <iostream>
#include <sstream>
#include <algorithm>
#include <vector>
#include <cstddef>
#include <cstring>
#include <iterator>
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include "../include/DataStructures.h"
#include "../include/FileManager.h"

using namespace std;

enum class Page { Dashboard, LostForm, FoundForm, Search, Items, Claims, Priority, Undo };
const sf::Color BG(17,25,40), SIDE(24,35,54), PANEL(32,46,68),
    BTN(42,59,84), BLUE(48,126,230), WHITE(240,244,250), MUTED(165,180,200);

struct UiButton {
    sf::FloatRect rect; string label; sf::Color color;
    UiButton(float x,float y,float w,float h,string s,sf::Color c=BTN)
        : rect(x,y,w,h), label(std::move(s)), color(c) {}
    bool hit(sf::Vector2f p) const { return rect.contains(p); }
    void draw(sf::RenderWindow& win,const sf::Font& font,bool hover=false) const {
        sf::RectangleShape r({rect.width,rect.height}); r.setPosition(rect.left,rect.top);
        r.setFillColor(hover?BLUE:color); r.setOutlineThickness(1);
        r.setOutlineColor(sf::Color(65,85,112)); win.draw(r);
        sf::Text t(label,font,16); t.setFillColor(WHITE);
        sf::FloatRect b=t.getLocalBounds();
        t.setPosition(rect.left+14,rect.top+(rect.height-b.height)/2-b.top-1); win.draw(t);
    }
};

void text(sf::RenderWindow& w,const sf::Font& f,const string& s,float x,float y,
          unsigned size=17,sf::Color c=WHITE) {
    sf::Text t(s,f,size); t.setFillColor(c); t.setPosition(x,y); w.draw(t);
}
void panel(sf::RenderWindow& w,float x,float y,float width,float height) {
    sf::RectangleShape r({width,height}); r.setPosition(x,y); r.setFillColor(PANEL);
    r.setOutlineThickness(1); r.setOutlineColor(sf::Color(55,70,95)); w.draw(r);
}
string lower(string s) { transform(s.begin(),s.end(),s.begin(),[](unsigned char c){return (char)tolower(c);}); return s; }

string getClipboardText() {
    if (!OpenClipboard(nullptr)) return "";
    HANDLE data = GetClipboardData(CF_TEXT);
    string result;
    if (data) {
        const char* ptr = static_cast<const char*>(GlobalLock(data));
        if (ptr) { result = ptr; GlobalUnlock(data); }
    }
    CloseClipboard();
    return result;
}

void setClipboardText(const string& value) {
    if (!OpenClipboard(nullptr)) return;
    EmptyClipboard();
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, value.size() + 1);
    if (memory) {
        char* ptr = static_cast<char*>(GlobalLock(memory));
        if (ptr) {
            memcpy(ptr, value.c_str(), value.size() + 1);
            GlobalUnlock(memory);
            if (!SetClipboardData(CF_TEXT, memory)) GlobalFree(memory);
        } else GlobalFree(memory);
    }
    CloseClipboard();
}

string chooseVideoFile() {
    char fileName[MAX_PATH] = {};
    OPENFILENAMEA dialog = {};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = nullptr;
    dialog.lpstrFile = fileName;
    dialog.nMaxFile = MAX_PATH;
    dialog.lpstrFilter =
        "Video Files\0*.mp4;*.avi;*.mov;*.mkv\0"
        "All Files\0*.*\0";
    dialog.nFilterIndex = 1;
    dialog.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
    return GetOpenFileNameA(&dialog) ? string(fileName) : string();
}

bool saveVideoForItem(const string& source, int itemId, string& relativePath) {
    size_t dot = source.find_last_of('.');
    if (dot == string::npos) return false;

    string extension = lower(source.substr(dot));
    if (extension != ".mp4" && extension != ".avi" &&
        extension != ".mov" && extension != ".mkv") return false;

    WIN32_FILE_ATTRIBUTE_DATA fileInfo;
    if (!GetFileAttributesExA(source.c_str(), GetFileExInfoStandard, &fileInfo))
        return false;

    unsigned long long fileSize =
        (static_cast<unsigned long long>(fileInfo.nFileSizeHigh) << 32) |
        fileInfo.nFileSizeLow;
    const unsigned long long maxVideoSize = 250ULL * 1024ULL * 1024ULL;
    if (fileSize == 0 || fileSize > maxVideoSize) return false;

    CreateDirectoryA("data", nullptr);
    CreateDirectoryA("data\\videos", nullptr);

    string fileName = "item_" + to_string(itemId) + extension;
    string destination = "data\\videos\\" + fileName;
    if (!CopyFileA(source.c_str(), destination.c_str(), TRUE)) return false;

    relativePath = "data/videos/" + fileName;
    return true;
}

bool openSavedVideo(const string& savedPath) {
    if (savedPath.empty()) return false;

    string normalizedPath = savedPath;
    replace(normalizedPath.begin(), normalizedPath.end(), '/', '\\');

    // Resolve relative video paths from the folder containing the EXE,
    // not from PowerShell/VS Code's possibly different working directory.
    string fullPath = normalizedPath;
    bool isAbsolute = (normalizedPath.size() > 2 && normalizedPath[1] == ':') ||
                      (normalizedPath.size() > 1 &&
                       normalizedPath[0] == '\\' && normalizedPath[1] == '\\');

    if (!isAbsolute) {
        char exePath[MAX_PATH] = {};
        DWORD exeLength = GetModuleFileNameA(nullptr, exePath, MAX_PATH);
        if (exeLength == 0 || exeLength >= MAX_PATH) return false;

        string exeDirectory(exePath);
        size_t lastSlash = exeDirectory.find_last_of("\\/");
        if (lastSlash == string::npos) return false;
        exeDirectory.resize(lastSlash);

        fullPath = exeDirectory + "\\" + normalizedPath;
    }

    DWORD attributes = GetFileAttributesA(fullPath.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES ||
        (attributes & FILE_ATTRIBUTE_DIRECTORY)) {
        return false;
    }

    HINSTANCE result = ShellExecuteA(nullptr, "open", fullPath.c_str(),
                                     nullptr, nullptr, SW_SHOWNORMAL);
    return reinterpret_cast<INT_PTR>(result) > 32;
}
int main() {
    sf::RenderWindow win(sf::VideoMode(1280,800),"Smart Lost & Found Management System");
    win.setFramerateLimit(60);
    sf::Font font;
    if(!font.loadFromFile("assets/fonts/arial.ttf")) {
        cerr<<"Font missing: assets/fonts/arial.ttf\n"; return 1;
    }

    ItemList items; AVLTree idIndex; ClaimQueue pending; UndoStack undo; PriorityHeap priorities;
    vector<Claim> claims=FileManager::loadClaims("data/claims.txt");
    vector<Item> loaded=FileManager::loadItems("data/items.txt");
    int nextItemId=1001, nextClaimId=5001;
    for(const auto& i:loaded) { items.add(i); idIndex.insert(i.id); nextItemId=max(nextItemId,i.id+1); }
    for(const auto& c:claims) { nextClaimId=max(nextClaimId,c.claimId+1); }
    pending.rebuild(claims);
    for(const auto& i:loaded) if(i.status!="Returned") priorities.insert(i);

    Page page=Page::Dashboard;
    vector<UiButton> nav={
        {20,145,240,43,"Dashboard"},{20,195,240,43,"Report Lost Item"},
        {20,245,240,43,"Report Found Item"},{20,295,240,43,"Search Items"},
        {20,345,240,43,"Manage Items"},{20,395,240,43,"Claim Requests"},
        {20,445,240,43,"Priority Items"},{20,495,240,43,"Undo Last Action"}
    };
    vector<Page> navPages={Page::Dashboard,Page::LostForm,Page::FoundForm,Page::Search,
        Page::Items,Page::Claims,Page::Priority,Page::Undo};

    // Form/search text fields. Tab/click selects a field; type to enter text.
    vector<string> fields(7);
    int activeField=0;
    vector<size_t> caret(8,0);
    sf::Clock caretClock;
    bool showCaret=true;
    string message="Ready. Choose an action from the left menu.";
    string searchQuery="";
    string selectedVideoPath; // temporary selection for the current Found Item form
    vector<UiButton> actions;

    auto snapshot=[&]() {
        Snapshot s; s.items=items.toVector(); s.claims=claims; undo.push(s);
    };
    auto rebuildIndexes=[&]() {
        idIndex.clear(); priorities.clear();
        for(const auto& i:items.toVector()) { idIndex.insert(i.id); if(i.status!="Returned") priorities.insert(i); }
        pending.rebuild(claims);
    };
    auto saveAll=[&]() {
        FileManager::saveItems("data/items.txt",items.toVector());
        FileManager::saveClaims("data/claims.txt",claims);
    };
    auto currentText = [&]() -> string& {
        return activeField==7 ? searchQuery : fields[activeField];
    };
    auto focusableFields = [&]() {
        if(page==Page::LostForm || page==Page::FoundForm) return vector<int>{0,1,2,3,4,5};
        if(page==Page::Search) return vector<int>{7};
        if(page==Page::Items) return vector<int>{0};
        if(page==Page::Claims) return vector<int>{0,1};
        return vector<int>{};
    };
    auto drawField=[&](float x,float y,float w,float h,const string& label,
                       const string& value,bool active,int fieldIndex) {
        text(win,font,label,x,y-23,14,MUTED);
        sf::RectangleShape r({w,h}); r.setPosition(x,y);
        r.setFillColor(sf::Color(22,33,51)); r.setOutlineThickness(active?2:1);
        r.setOutlineColor(active?BLUE:sf::Color(75,91,115)); win.draw(r);
        sf::Text entry(value.empty()?" ":value,font,16);
        entry.setFillColor(WHITE);
        entry.setPosition(x+10,y+9);
        win.draw(entry);
        if(active && showCaret) {
            size_t pos=min(caret[fieldIndex],value.size());
            sf::Vector2f cp=entry.findCharacterPos(pos);
            sf::RectangleShape cursor(sf::Vector2f(1.5f,21.f));
            cursor.setPosition(cp.x, y+10);
            cursor.setFillColor(WHITE);
            win.draw(cursor);
        }
    };

    while(win.isOpen()) {
        sf::Vector2i mp=sf::Mouse::getPosition(win);
        sf::Vector2f mouse((float)mp.x,(float)mp.y);
        sf::Event ev;
        while(win.pollEvent(ev)) {
            if(ev.type==sf::Event::Closed) win.close();
            if(ev.type==sf::Event::MouseButtonPressed && ev.mouseButton.button==sf::Mouse::Left) {
                sf::Vector2f p((float)ev.mouseButton.x,(float)ev.mouseButton.y);
                bool changedPage=false;
                for(size_t i=0;i<nav.size();++i) if(nav[i].hit(p)) {
                    page=navPages[i]; activeField=0; changedPage=true;
                    if(page==Page::FoundForm) selectedVideoPath.clear();
                    message="Selected: "+nav[i].label;
                }
                if(!changedPage) {
                    bool fieldHit=false;
                    if(page==Page::LostForm || page==Page::FoundForm) {
                        for(int i=0;i<6;++i) {
                            float y=205+(i/2)*115, x=(i%2==0)?315:760;
                            if(sf::FloatRect(x,y,390,42).contains(p)) {
                                activeField=i; fieldHit=true;
                            }
                        }
                    } else if(page==Page::Search && sf::FloatRect(315,205,560,44).contains(p)) {
                        activeField=7; fieldHit=true;
                    } else if(page==Page::Items && sf::FloatRect(315,205,300,44).contains(p)) {
                        activeField=0; fieldHit=true;
                    } else if(page==Page::Claims) {
                        if(sf::FloatRect(315,230,350,44).contains(p)) { activeField=0; fieldHit=true; }
                        if(sf::FloatRect(700,230,450,44).contains(p)) { activeField=1; fieldHit=true; }
                    }
                    if(fieldHit) caret[activeField]=min(caret[activeField],currentText().size());
                }
                if(page==Page::FoundForm && sf::FloatRect(315,555,190,42).contains(p)) {
                    string chosen = chooseVideoFile();
                    if(!chosen.empty()) {
                        selectedVideoPath = chosen;
                        size_t slash = selectedVideoPath.find_last_of("/\\\\");
                        message = "Video selected: " + selectedVideoPath.substr(
                            slash == string::npos ? 0 : slash + 1);
                    } else {
                        message = "Video selection cancelled.";
                    }
                }
                if(page==Page::LostForm || page==Page::FoundForm) {
                    if(sf::FloatRect(315,625,180,45).contains(p)) {
                        if(fields[0].empty()||fields[1].empty()||fields[2].empty()) {
                            message="Enter at least item name, category and location.";
                        } else {
                            Item it; it.id=nextItemId; it.name=fields[0]; it.category=fields[1];
                            it.location=fields[2]; it.date=fields[3].empty()?"Not specified":fields[3];
                            it.description=fields[4]; it.priority=(lower(fields[5])=="high"?2:(lower(fields[5])=="urgent"?3:1));
                            it.type=(page==Page::LostForm?"Lost":"Found");
                            it.status=(it.type=="Found"?"Available":"Lost");

                            bool videoReady = true;
                            if(page==Page::FoundForm && !selectedVideoPath.empty()) {
                                videoReady = saveVideoForItem(selectedVideoPath, it.id, it.videoPath);
                                if(!videoReady)
                                    message="Video could not be saved. Use MP4, AVI, MOV or MKV under 250 MB.";
                            }
                            if(videoReady) {
                                ++nextItemId;
                                snapshot(); items.add(it); idIndex.insert(it.id); priorities.insert(it); saveAll();
                                message="Item successfully registered. Item ID: "+to_string(it.id);
                                if(!it.videoPath.empty()) message += " (video attached)";
                                fields.assign(7,""); caret.assign(8,0); selectedVideoPath.clear();
                            }
                        }
                    }
                    if(sf::FloatRect(515,625,150,45).contains(p)) {
                        fields.assign(7,""); caret.assign(8,0); selectedVideoPath.clear();
                        message="Form cleared.";
                    }
                }
                if(page==Page::Search) {
                    if(sf::FloatRect(900,205,145,44).contains(p)) {
                        searchQuery=fields[0]; message="Search results updated.";
                    }
                }
                if(page==Page::Claims && sf::FloatRect(315,625,210,45).contains(p)) {
                    Claim c; c.claimId=nextClaimId++; c.itemId=0;
                    c.claimant=fields[0].empty()?"Guest":fields[0];
                    c.details=fields[1].empty()?"Claim submitted for review":fields[1];
                    snapshot(); claims.push_back(c); pending.enqueue(c); saveAll();
                    fields.assign(7,""); caret.assign(8,0); message="Claim added to pending queue.";
                }
                if(page==Page::Claims && sf::FloatRect(540,625,210,45).contains(p)) {
                    Claim c;
                    if(pending.dequeue(c)) {
                        snapshot();
                        for(auto& stored:claims) if(stored.claimId==c.claimId) { stored.status="Reviewed"; break; }
                        saveAll(); message="Oldest pending claim marked as reviewed.";
                    } else message="There are no pending claims.";
                }
                if(page==Page::Items && sf::FloatRect(315,625,180,45).contains(p)) {
                    if(!fields[0].empty()) {
                        int id=0; try{id=stoi(fields[0]);}catch(...){}
                        Item removed;
                        if(idIndex.contains(id) && items.find(id)) {
                            snapshot();
                            items.remove(id,&removed);
                            idIndex.remove(id); rebuildIndexes(); saveAll();
                            message="Item deleted.";
                        } else message="Item ID was not found.";
                    } else message="Enter an Item ID in the field above.";
                }
                if(page==Page::Items && sf::FloatRect(515,625,190,45).contains(p)) {
                    int id=0;
                    try { if(!fields[0].empty()) id=stoi(fields[0]); } catch(...) {}
                    const Item* found = items.find(id);
                    if(!found) message="Enter a valid Item ID first.";
                    else if(found->videoPath.empty()) message="This item has no attached video.";
                    else if(!openSavedVideo(found->videoPath)) message="Could not open the saved video.";
                    else message="Opening item video in your default video player.";
                }
                if(page==Page::Undo && sf::FloatRect(315,205,200,45).contains(p)) {
                    Snapshot s;
                    if(undo.pop(s)) {
                        items.clear(); for(const auto& i:s.items) items.add(i);
                        claims=s.claims; rebuildIndexes(); saveAll();
                        message="Previous state restored.";
                    } else message="Nothing to undo.";
                }
            }
            if(ev.type==sf::Event::TextEntered) {
                if(activeField>=0 && activeField<8) {
                    string& value=currentText();
                    if(ev.text.unicode>=32 && ev.text.unicode<127 && value.size()<200) {
                        value.insert(value.begin()+static_cast<string::difference_type>(caret[activeField]),
                                     static_cast<char>(ev.text.unicode));
                        ++caret[activeField];
                    }
                }
            }
            if(ev.type==sf::Event::KeyPressed) {
                bool ctrl=ev.key.control;
                if(ctrl && ev.key.code==sf::Keyboard::V) {
                    if(activeField>=0 && activeField<8) {
                        string clip=getClipboardText();
                        string& value=currentText();
                        if(value.size()+clip.size()>200) clip.resize(200-value.size());
                        value.insert(caret[activeField],clip);
                        caret[activeField]+=clip.size();
                    }
                } else if(ctrl && (ev.key.code==sf::Keyboard::C || ev.key.code==sf::Keyboard::X)) {
                    if(activeField>=0 && activeField<8) {
                        string& value=currentText();
                        setClipboardText(value);
                        if(ev.key.code==sf::Keyboard::X) { value.clear(); caret[activeField]=0; }
                    }
                } else if(activeField>=0 && activeField<8) {
                    string& value=currentText();
                    size_t& pos=caret[activeField];
                    if(ev.key.code==sf::Keyboard::BackSpace && pos>0) {
                        value.erase(pos-1,1); --pos;
                    } else if(ev.key.code==sf::Keyboard::Delete && pos<value.size()) {
                        value.erase(pos,1);
                    } else if(ev.key.code==sf::Keyboard::Left && pos>0) --pos;
                    else if(ev.key.code==sf::Keyboard::Right && pos<value.size()) ++pos;
                    else if(ev.key.code==sf::Keyboard::Home) pos=0;
                    else if(ev.key.code==sf::Keyboard::End) pos=value.size();
                }
                if(ev.key.code==sf::Keyboard::Tab) {
                    vector<int> valid=focusableFields();
                    if(!valid.empty()) {
                        auto it=find(valid.begin(),valid.end(),activeField);
                        if(ev.key.shift) {
                            if(it==valid.end() || it==valid.begin()) activeField=valid.back();
                            else activeField=*prev(it);
                        } else {
                            if(it==valid.end() || next(it)==valid.end()) activeField=valid.front();
                            else activeField=*next(it);
                        }
                        caret[activeField]=min(caret[activeField],currentText().size());
                    }
                }
            }
        }

        if(caretClock.getElapsedTime().asMilliseconds()>=500) {
            showCaret=!showCaret; caretClock.restart();
        }
        win.clear(BG);
        sf::RectangleShape sidebar({280,800}); sidebar.setFillColor(SIDE); win.draw(sidebar);
        text(win,font,"SMART FIND",25,30,25,BLUE); text(win,font,"LOST & FOUND SYSTEM",27,70,12,MUTED);
        text(win,font,"MAIN MENU",25,112,13,MUTED);
        for(size_t i=0;i<nav.size();++i) nav[i].draw(win,font,nav[i].hit(mouse));
        sf::RectangleShape header({1000,75}); header.setPosition(280,0); header.setFillColor(SIDE); win.draw(header);
        string title;
        switch(page) {
            case Page::Dashboard:title="Dashboard";break; case Page::LostForm:title="Report Lost Item";break;
            case Page::FoundForm:title="Report Found Item";break; case Page::Search:title="Search Items";break;
            case Page::Items:title="Manage Items";break; case Page::Claims:title="Claim Requests";break;
            case Page::Priority:title="Priority Items";break; case Page::Undo:title="Undo Operations";break;
        }
        text(win,font,title,310,24,23); text(win,font,"Desktop Application",1050,30,14,MUTED);

        if(page==Page::Dashboard) {
            text(win,font,"Welcome to Smart Lost & Found",310,115,29);
            text(win,font,"Manage lost and found belongings easily.",310,160,16,MUTED);
            auto all=items.toVector(); int lost=0,found=0,returned=0;
            for(const auto& i:all) { if(i.type=="Lost")++lost; if(i.type=="Found")++found; if(i.status=="Returned")++returned; }
            string vals[]={to_string(items.size()),to_string(lost),to_string(found),to_string(pending.toVector().size())};
            string labs[]={"TOTAL ITEMS","LOST ITEMS","FOUND ITEMS","PENDING CLAIMS"};
            sf::Color cols[]={BLUE,sf::Color(235,165,55),sf::Color(50,190,130),sf::Color(190,105,220)};
            for(int i=0;i<4;++i) {
                float x=290+i*245; sf::RectangleShape c({225,125}); c.setPosition(x,225); c.setFillColor(PANEL); c.setOutlineThickness(1); c.setOutlineColor(sf::Color(55,70,95)); win.draw(c);
                sf::RectangleShape stripe({5,125}); stripe.setPosition(x,225); stripe.setFillColor(cols[i]); win.draw(stripe);
                text(win,font,labs[i],x+18,248,14,MUTED); text(win,font,vals[i],x+18,285,30);
            }
            panel(win,290,390,960,280); text(win,font,"Recent Items",315,410,21);
            auto v=items.toVector(); int y=455;
            for(int i=max(0,(int)v.size()-4);i<(int)v.size();++i) {
                text(win,font,"#"+to_string(v[i].id)+"  "+v[i].name+"  |  "+v[i].type+"  |  "+v[i].status,315,y,15,MUTED); y+=42;
            }
            if(v.empty()) text(win,font,"No items registered yet.",315,465,16,MUTED);
        }
        else if(page==Page::LostForm || page==Page::FoundForm) {
            text(win,font,"Enter item information. Click a field and type.",315,115,17,MUTED);
            string labels[]={"Item name","Category","Location","Date (optional)","Description","Priority: Normal / High / Urgent","(Reserved field)"};
            for(int i=0;i<6;++i) {
                float x=(i%2==0)?315:760, y=205+(i/2)*115;
                drawField(x,y,390,42,labels[i],fields[i],activeField==i,i);
            }
            if(page==Page::FoundForm) {
                UiButton video(315,555,190,42,"Choose Item Video",sf::Color(48,105,145));
                video.draw(win,font,video.hit(mouse));
                string videoLabel = selectedVideoPath.empty() ? "No video selected" : selectedVideoPath;
                size_t slash = videoLabel.find_last_of("/\\\\");
                if(slash != string::npos) videoLabel = videoLabel.substr(slash+1);
                text(win,font,videoLabel,520,568,14,MUTED);
                text(win,font,"MP4 / AVI / MOV / MKV, maximum 250 MB",520,590,12,MUTED);
            }
            UiButton add(315,625,180,45,"Submit Report",BLUE), clear(515,625,150,45,"Clear Form");
            add.draw(win,font,add.hit(mouse)); clear.draw(win,font,clear.hit(mouse));
        }
        else if(page==Page::Search) {
            text(win,font,"Search by item name, category, location or description.",315,140,16,MUTED);
            drawField(315,205,560,44,"Search text",searchQuery,activeField==7,7);
            UiButton search(900,205,145,44,"Search",BLUE); search.draw(win,font,search.hit(mouse));
            panel(win,315,285,900,350); text(win,font,"Matching items",335,300,20);
            auto results=searchQuery.empty()?items.toVector():items.searchText(searchQuery);
            int y=350, shown=0;
            for(const auto& i:results) if(shown<7) {
                text(win,font,"ID "+to_string(i.id)+" | "+i.name+" | "+i.category+" | "+i.location+" | "+i.type,335,y,14,MUTED); y+=38; ++shown;
            }
            if(results.empty()) text(win,font,"No matching records.",335,355,15,MUTED);
        }
        else if(page==Page::Items) {
            text(win,font,"Enter an Item ID, then select Delete. Search uses the AVL Tree index.",315,135,16,MUTED);
            drawField(315,205,300,44,"Item ID to delete",fields[0],activeField==0,0);
            UiButton del(315,625,180,45,"Delete Item",sf::Color(160,65,70));
            UiButton openVideo(515,625,190,45,"Open Item Video",BLUE);
            del.draw(win,font,del.hit(mouse)); openVideo.draw(win,font,openVideo.hit(mouse));
            panel(win,650,190,565,445); text(win,font,"All registered items",670,210,20);
            auto v=items.toVector(); int y=255;
            for(int i=max(0,(int)v.size()-9);i<(int)v.size();++i) {
                string row = to_string(v[i].id)+" | "+v[i].name+" | "+v[i].status;
                if(!v[i].videoPath.empty()) row += " | Video attached";
                text(win,font,row,670,y,14,MUTED); y+=37;
            }
            if(v.empty()) text(win,font,"No items available.",670,260,15,MUTED);
        }
        else if(page==Page::Claims) {
            text(win,font,"Claims are processed in FIFO order (first submitted, first reviewed).",315,135,16,MUTED);
            drawField(315,230,350,44,"Claimant name",fields[0],activeField==0,0);
            drawField(700,230,450,44,"Claim details",fields[1],activeField==1,1);
            UiButton submit(315,625,210,45,"Submit Claim",BLUE), process(540,625,210,45,"Process Oldest");
            submit.draw(win,font,submit.hit(mouse)); process.draw(win,font,process.hit(mouse));
            panel(win,315,320,900,270); text(win,font,"Claim history / queue",335,338,20);
            int y=385;
            for(const auto& c:claims) { text(win,font,"#"+to_string(c.claimId)+" | "+c.claimant+" | "+c.details+" | "+c.status,335,y,14,MUTED); y+=32; if(y>565)break; }
            if(claims.empty()) text(win,font,"No claims submitted.",335,390,15,MUTED);
        }
        else if(page==Page::Priority) {
            text(win,font,"Max Heap ordering: Urgent, then High, then Normal.",315,135,16,MUTED);
            panel(win,315,190,900,445); text(win,font,"Priority queue",335,210,20);
            auto ordered=priorities.sortedItems(); int y=260;
            for(const auto& i:ordered) {
                string p=i.priority==3?"Urgent":(i.priority==2?"High":"Normal");
                text(win,font,"Priority: "+p+" | ID "+to_string(i.id)+" | "+i.name,335,y,16,MUTED); y+=42;
                if(y>600)break;
            }
            if(ordered.empty()) text(win,font,"No priority items.",335,260,15,MUTED);
        }
        else if(page==Page::Undo) {
            text(win,font,"Undo restores the previous saved in-memory state for supported actions.",315,145,16,MUTED);
            UiButton u(315,205,200,45,"Undo Last Action",BLUE); u.draw(win,font,u.hit(mouse));
            text(win,font,"Use Undo immediately after adding or deleting an item, or submitting a claim.",315,285,15,MUTED);
        }

        sf::RectangleShape status({970,34}); status.setPosition(290,720); status.setFillColor(SIDE); win.draw(status);
        text(win,font,message,305,727,13,MUTED);
        win.display();
    }
    return 0;
}
