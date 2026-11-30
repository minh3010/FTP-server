#ifndef FTPACCOUNT_H_
#define FTPACCOUNT_H_
#include <filesystem>
#include <fstream>
#include "serverconfig.h"
namespace fs = std::filesystem;
class FTPAccount: public Account
{
protected:
    bool read;
    bool write;
public:
    FTPAccount();
    FTPAccount(string username);
    ~FTPAccount();
    string getUsername() const;
    bool Readable() const
    {
        return this->read;
    }
    bool Writeable() const
    {
        return this->write;
    }
    void setRead(bool read)
    {
        this->read = read;
    }
    void setWrite(bool write)
    {
        this->write = write;
    }
};

class FTPServerConfig: public ServerConfig
{
private:
    unsigned short connTimeout = 0;
    fs::path rootDir;
public:
    FTPServerConfig();
    ~FTPServerConfig();
    void setConnTimeout(unsigned short timeout);
    void setRootDir(const fs::path& dir);
    const fs::path& getRootDir(){
        return this->rootDir;
    }
    
    void loadAccountsFromFile(const string& fileName);
    void loadServerConfig(const string& confFileName);
    bool isValidAccount(const string& accountName); 
    // Kiem tra quyen cua tai khoan (needWrite=false: quyen doc, true: quyen ghi)
    bool authorize(const string& username, bool needWrite = false );
 // Doi duong dan ao cua client (currDir + arg) thanh duong dan that nam trong rootDir.
    bool resolvePath(const string& currDir, const string& arg, fs::path& real, string& virt);
// Duong dan that co ton tai (tep hoac thu muc) hay khong
    bool dirExisted(const fs::path& real);
    // Duong dan that co ton tai va la thu muc hay khong (CWD)
    bool folderExisted(const fs::path& real);
// tao thu muc moi (MKD)
    bool createFolder(const fs::path& real);
// Duong dan that co ton tai va la tep thuong hay khong (dung cho DELE)
    bool fileExisted(const fs::path& real);
    // Xoa mot tep. false neu that bai.
    bool deleteFile(const fs::path& real);
     // Mo tep de ghi (tao moi hoac ghi de) cho STOR. Thu muc cha phai ton tai. false neu that bai.
    bool openForStore(const fs::path& real, std::ofstream& out);

    bool listDirectory(const fs::path& real, string& out);
};


#endif // FTPACCOUNT_H_
