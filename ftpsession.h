#ifndef FTPSESSION_H_INCLUDED
#define FTPSESSION_H_INCLUDED
#include <vector>
#include "tcpserversocket.h"
#include "session.h"
#include "ftpserverconfig.h"
#include <cstdint>
// #define STATUS_INIT     0
// #define STATUS_FROM     1
// #define STATUS_TO       2


// cac lenh trong ban tin FTP request
#define USER  "USER"
#define PASS  "PASS"
#define QUIT  "QUIT"
#define PASV  "PASV"
#define STOR  "STOR"
#define DELE  "DELE"
#define MKD   "MKD"
#define CWD   "CWD"
#define LIST  "LIST"

#ifndef QUIT
    #define QUIT  "QUIT"
#endif // QUIT
// Thong so che do PASV cua phien: dia chi server va cong du lieu (cong = p1*256 + p2)
struct PasvParams
{
    bool valid = false;         // da goi PASV thanh cong va chua dung
    string ip;                  // dang "a.b.c.d"
    unsigned short port = 0;
    unsigned short p1 = 0;      // byte cao cua cong
    unsigned short p2 = 0;      // byte thap cua cong
};

struct FTPSessionInfo
{
    
    string username;
    string currDir="/";
    bool loggedIn=false;        // da gui USER hop le
    bool authenticated=false;   // da gui PASS dung (moi duoc dung PASV/LIST...)
    PasvParams pasvParams;      // thong tin ket noi du lieu (do PASV luu lai)
    TcpServerSocket* dataListener=nullptr; // cong lang nghe cua kenh du lieu (che do PASV)

    const string& getUsername() const { return username; }
    void setUsername(const string& name) { username = name; }
    void setCurrDir(const string& dir) { currDir = dir; }
    void setPasvParam(const string& ip, unsigned short port)
    {
        pasvParams.valid = true;
        pasvParams.ip = ip;
        pasvParams.port = port;
        pasvParams.p1 = port >> 8;
        pasvParams.p2 = port & 0xFF;
    }
    void clearPasvParam() { pasvParams = PasvParams(); }
};

class FTPSession : public Session
{
    FTPSessionInfo* info;
    string response;
    void reset();
    FTPServerConfig* getServerConfig(){return (FTPServerConfig*)conf;}
    void sendReply(const string& msg, bool append = false);

    void closeDataChannel();
public:
    FTPSession(TcpSocket* slave,ServerConfig* conf);
    ~FTPSession();
    const string& getResponse() const {return response;}
    void doUser(char* cmd_argv[], int cmd_argc);
    void doPass(char* cmd_argv[], int cmd_argc);
    void doPasv(char* cmd_argv[], int cmd_argc);
    void doList(char* cmd_argv[], int cmd_argc);
    void doStor(char* cmd_argv[], int cmd_argc);
    void doDele(char* cmd_argv[], int cmd_argc);
    void doMkd(char* cmd_argv[], int cmd_argc);
    void doCwd(char* cmd_argv[], int cmd_argc);
    void doQuit(char* cmd_argv[], int cmd_argc);
    void doUnknown(char* cmd_argv[], int cmd_argc);
    // void setCurrCmd(const char* cmdName);
};



#endif // FTPSESSION_H_INCLUDED