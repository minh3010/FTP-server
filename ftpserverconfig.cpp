#include <fstream>
#include <iostream>
#include <cstring>
#include <cstdio>
#include <ctime>
#include <chrono>
#include <vector>
#include <algorithm>
#include "ftpserverconfig.h"
using namespace std;

FTPAccount::FTPAccount()
{
}
FTPAccount::FTPAccount(string username):Account(username)
{

}

FTPAccount::~FTPAccount()
{
}

string FTPAccount::getUsername() const
{
    return this->username;
}


// Thu muc goc mac dinh cua server (nam trong repo), dung khi ftp.conf khong co "root-dir"
const char FTP_DEFAULT_ROOT_DIR[] = "ftp_root";

FTPServerConfig::FTPServerConfig()
{
    setRootDir(FTP_DEFAULT_ROOT_DIR);
}

FTPServerConfig::~FTPServerConfig()
{
}


bool FTPServerConfig::isValidAccount(const string& accountName)
{
    return isValidUser(accountName);
}

void FTPServerConfig::setConnTimeout(unsigned short timeout)
{
    connTimeout = timeout;
}
void FTPServerConfig::setRootDir(const fs::path& dir)
{
    // Luon luu duong dan tuyet doi, da chuan hoa (duong dan tuong doi tinh tu thu muc dang chay)
    // de resolvePath so sanh "nam trong root" dung duoc.
    fs::path p = dir;
    std::error_code ec;
    if(p.is_relative())
        p = fs::current_path(ec) / p;
    fs::path canon = fs::weakly_canonical(p, ec);
    rootDir = ec ? p.lexically_normal() : canon;
}

void FTPServerConfig::loadServerConfig(const string& confFileName)
{

}

void FTPServerConfig::loadAccountsFromFile(const string& fileName)
{
    ifstream f(fileName,ios::in);
    if(!f.good())
    {
        throw ServerConfigException("can not open FTP account list file\n");
    }
    else
    {
        char str[128];
        while(!f.eof())
        {
            f.getline(str,128);
            if(strlen(str)>0)
            {
                FTPAccount* acc = new FTPAccount();
                acc->setUserName(str);
                // Đọc mật khẩu và quyền truy cập từ file cấu hình
                char* token = strtok(str, ",");
                if (token != nullptr) {
                    acc->setUserName(token);
                    token = strtok(nullptr, ",");
                    if (token != nullptr) {
                        acc->setPassword(token);
                        token = strtok(nullptr, ",");
                        if (token != nullptr) {
                            acc->setRead(strcmp(token, "true") == 0);
                            token = strtok(nullptr, ",");
                            if (token != nullptr) {
                                acc->setWrite(strcmp(token, "true") == 0);
                            }
                        }
                    }
                }
                addAccount(acc);
            }
        }
        cout << "FTP Server accounts loaded from file: " << fileName << endl;
        f.close();
    }
}


bool FTPServerConfig::authorize(const string& username, bool needWrite)
{
    FTPAccount* acc = dynamic_cast<FTPAccount*>(getAccount(username));

    // Không tìm thấy tài khoản 
    if(acc == NULL)
        return false;


    return needWrite ? acc->Writeable() : acc->Readable();
}

static bool isInside(const fs::path& root, const fs::path& p)
{
   
    auto r = std::mismatch(root.begin(), root.end(), p.begin(), p.end());

  
    return r.first == root.end();
}

bool FTPServerConfig::resolvePath(const string& currDir, const string& arg, fs::path& real, string& virt)
{
   
    if(rootDir.empty())
        return false;

    string full = (!arg.empty() && arg[0]=='/') ? arg : currDir + "/" + arg;

    vector<string> parts;
    size_t start = 0;
    while(start <= full.size())
    {
        // Tìm dấu "/" tiếp theo; không còn thì lấy đến hết chuỗi.
        size_t end = full.find('/', start);
        if(end == string::npos)
            end = full.size();

        // seg là một "mảnh" nằm giữa hai dấu "/".
        string seg = full.substr(start, end - start);

        if(seg == "..")
        {
            if(!parts.empty())
                parts.pop_back();
        }
            else if(!seg.empty() && seg != ".")
        {
            if(seg.find_first_of("\\:*?\"<>|") != string::npos
               || seg.back() == '.' || seg.back() == ' ')
                return false;
            parts.push_back(seg);
        }
        start = end + 1;            
    }

    
    virt = "/";
    fs::path rel;
    for(size_t i = 0; i < parts.size(); i++)
    {
        if(i > 0)
            virt += "/";
        virt += parts[i];
        rel /= parts[i];            
    }


    std::error_code ec;
    fs::path p = fs::weakly_canonical(rootDir / rel, ec);

    
    if(ec || !isInside(rootDir, p))
        return false;

    real = p;       // trả đường dẫn thật cho nơi gọi
    return true;
}

bool FTPServerConfig::dirExisted(const fs::path& real)
{
    std::error_code ec;
    return fs::exists(real, ec);
}

// Ton tai va phai la THU MUC (mot tep thi khong tinh)
bool FTPServerConfig::folderExisted(const fs::path& real)
{
    std::error_code ec;
    return fs::is_directory(real, ec) && !ec;
}

// Tao dung mot thu muc moi. Neu thu muc cha chua co thi that bai (khong tao day chuyen).
bool FTPServerConfig::createFolder(const fs::path& real)
{
    std::error_code ec;
    bool created = fs::create_directory(real, ec);
    return created && !ec;
}
// Ton tai va phai la TEP THUONG (thu muc thi khong tinh)
bool FTPServerConfig::fileExisted(const fs::path& real)
{
    std::error_code ec;
    return fs::is_regular_file(real, ec) && !ec;
}

bool FTPServerConfig::deleteFile(const fs::path& real)
{
    std::error_code ec;
    return fs::remove(real, ec) && !ec;
}
// Mo tep de ghi nhi phan. Neu la thu muc, hoac thu muc cha chua co thi that bai.
bool FTPServerConfig::openForStore(const fs::path& real, std::ofstream& out)
{
    std::error_code ec;
    if(fs::is_directory(real, ec))
        return false;
    if(!fs::is_directory(real.parent_path(), ec))
        return false;
    out.open(real, std::ios::binary | std::ios::trunc);
    return out.is_open();
}







static string formatPerms(fs::file_status st)
{
    
    static const fs::perms bits[9] = {
        fs::perms::owner_read,  fs::perms::owner_write,  fs::perms::owner_exec,
        fs::perms::group_read,  fs::perms::group_write,  fs::perms::group_exec,
        fs::perms::others_read, fs::perms::others_write, fs::perms::others_exec };

   
    static const char letters[] = "rwxrwxrwx";

    string s(10, '-');                          
    s[0] = fs::is_directory(st) ? 'd' : '-';    

    for(int i = 0; i < 9; i++)
    {
        if((st.permissions() & bits[i]) != fs::perms::none)
            s[i + 1] = letters[i];
    }
    return s;
}


static string formatTime(fs::file_time_type ft)
{
    
    static const char* MONTHS[] = {"Jan","Feb","Mar","Apr","May","Jun",
                                   "Jul","Aug","Sep","Oct","Nov","Dec"};
    using namespace std::chrono;


    auto sctp = time_point_cast<system_clock::duration>(
                    ft - fs::file_time_type::clock::now() + system_clock::now());
    time_t t = system_clock::to_time_t(sctp);   
    time_t now = time(nullptr);                 
    tm tmv;
#ifdef _WIN32
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif

    char buf[32];
    
    if(t > now || now - t > 15552000)
        snprintf(buf, sizeof(buf), "%s %2d  %d", MONTHS[tmv.tm_mon], tmv.tm_mday, tmv.tm_year + 1900);
    else
        snprintf(buf, sizeof(buf), "%s %2d %02d:%02d", MONTHS[tmv.tm_mon], tmv.tm_mday, tmv.tm_hour, tmv.tm_min);
    return buf;
}
static string formatListLine(const fs::path& p)
{
    std::error_code ec;
    fs::file_status st = fs::status(p, ec);
    unsigned long long size = 0;
    if(!ec && fs::is_regular_file(st))
    {
        auto sz = fs::file_size(p, ec);
        if(!ec)
            size = sz;
    }
    ec.clear();
    string when = formatTime(fs::last_write_time(p, ec));
    char buf[64];
    snprintf(buf, sizeof(buf), " 1 ftp ftp %12llu ", size);
    return formatPerms(st) + buf + when + " " + p.filename().string() + "\r\n";
}
bool FTPServerConfig::listDirectory(const fs::path& real, string& out)
{
    out.clear();
    std::error_code ec;

    
    if(!fs::is_directory(real, ec))
    {
        out = formatListLine(real);
        return true;
    }

   
    vector<fs::path> entries;
    fs::directory_iterator it(real, fs::directory_options::skip_permission_denied, ec);
    if(ec)
        return false;                           

   
    for(fs::directory_iterator end; it != end; it.increment(ec))
    {
        if(ec)
            return false;                       
        entries.push_back(it->path());
    }

    std::sort(entries.begin(), entries.end());

  
    for(const auto& p : entries)
        out += formatListLine(p);
    return true;
}
