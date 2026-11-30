#include <cstring>
#include <algorithm>    // std::find
#include <fstream>
#include <iostream>
#include <memory>
#include <chrono>
#include <ctime>
#include <cstdio>
#include "ftpsession.h"
#include "ftpserverconfig.h"

// So giay toi da cho client mo ket noi du lieu sau lenh LIST
static const long DATA_ACCEPT_TIMEOUT = 1000;

FTPSession::FTPSession(TcpSocket* slave,ServerConfig* conf):Session(slave,conf)
{
    this->info = new FTPSessionInfo();
    this->quitSession = false;
    //this->info->status = STATUS_INIT;
}

void FTPSession::reset()
{
    //this->info->status = STATUS_INIT;
    this->info->currDir = "/";
    this->info->loggedIn = false;
}

FTPSession::~FTPSession()
{
    delete info;
}

void FTPSession::doUser(char* cmd_argv[], int cmd_argc)
{
    // info->authenticated = false;    // gui lai USER thi phai dang nhap lai
    if(cmd_argc==2)
    {
        string username(cmd_argv[1]);
        if(getServerConfig()->isValidUser(username))
        {
            info->loggedIn = true;
            info->username = username;
            response = "331 Please, specify the password\r\n";
            slave->send(response);
            //info->status = STATUS_FROM;
        }
        else
        {
            response = "530 Not logged in\r\n";
            slave->send(response);
        }
    }
    else
    {
        response = "501 Invalid parameter\r\n";
        slave->send(response);
    }
}
void FTPSession::doPass(char* cmd_argv[], int cmd_argc)
{
    if(info->loggedIn==false){
        slave->send("503 Bad sequence of commands\r\n");
    }
    else if(cmd_argc==2)
    {
        string password(cmd_argv[1]);
        if(getServerConfig()->authenticate(info->username,password))
        {
            info->loggedIn = true;
            info->authenticated = true;
            response = "230 Login successful\r\n";
            slave->send(response);
            //info->status = STATUS_TO;
        }
        else
        {
            response = "530 Not logged in\r\n";
            slave->send(response);
        }
    }
    else
    {
        response = "501 Invalid parameter\r\n";
        slave->send(response);
    }
}
// void SMTPSession::doMail(char* cmd_argv[], int cmd_argc)
// {
//     /*if(info->status==STATUS_INIT){
//         slave->send("503 Bad sequence of commands\r\n");
//     }
//     else */
//     if(cmd_argc==2)
//     {
//         if(strncmp(cmd_argv[1],"FROM:",5)!=0)
//         {
//             response = "501 Invalid parameter\r\n";
//             slave->send(response);
//             return;
//         }
//         else
//         {
//             char* fromAddr = cmd_argv[1] + 5;
//             // trim all space on the left
//             // while(*fromAddr==' ')fromAddr++;
//             // trim < and >
//             char* p = strchr(fromAddr,'<');
//             if(p!=NULL)
//             {
//                 char* q = strchr(fromAddr,'>');
//                 if(q!=NULL)
//                 {
//                     *q = 0;
//                     fromAddr = p+1;
//                 }
//                 else
//                 {
//                     response = "501 Invalid parameter\r\n";
//                     slave->send(response);
//                     return;
//                 }
//             }
//             //trim all space on the right
//             int len = strlen(fromAddr);
//             int i=1;
//             while(*(fromAddr+len-i)==' ')
//             {
//                 *(fromAddr+len-i) = 0;
//                 i++;
//             }
//             // check email format
//             p = strchr(fromAddr,'@');
//             if(p==NULL)
//             {
//                 response = "501 Invalid parameter\r\n";
//                 slave->send(response);
//                 return;
//             }
//             else
//             {
//                 char* q = strchr(p+1,'.');
//                 if(q==NULL)
//                 {
//                     response = "501 Invalid parameter\r\n";
//                     slave->send(response);
//                     return;
//                 }
//             }
//             // check whether user and domain name is valid or not
//             SMTPServerConfig* smtpConf = dynamic_cast<SMTPServerConfig*>(this->conf);
//             if(smtpConf->isValidEmailAccount(fromAddr))
//             {
//                 info->fromAddress = fromAddr;
//                 response = "250 Sender \"" + info->fromAddress + "\" OK...\r\n";
//                 slave->send(response);
//                 info->status = STATUS_FROM;
//             }
//             else
//             {
//                 response = "504 Not local user\r\n";
//                 slave->send(response);
//             }
//         }
//     }
//     else
//     {
//         response = "501 Invalid parameter\r\n";
//         slave->send(response);
//     }
// }

// void SMTPSession::doRcpt(char* cmd_argv[], int cmd_argc)
// {
//     if(info->status==STATUS_INIT)
//     {
//         response = "503 Bad sequence of commands\r\n";
//         slave->send(response);
//     }
//     else if(cmd_argc==2)
//     {
//         //...
//         if(strncmp(cmd_argv[1],"TO:",3)!=0)
//         {
//             response= "501 Invalid parameter\r\n";
//             slave->send(response);
//         }
//         else
//         {
//             char* toAddr = cmd_argv[1] + 3;

//             // trim all space on the left
//             // while(*fromAddr==' ')fromAddr++;
//             // trim < and >
//             char* p = strchr(toAddr,'<');
//             if(p!=NULL)
//             {
//                 char* q = strchr(toAddr,'>');
//                 if(q!=NULL)
//                 {
//                     *q = 0;
//                     toAddr = p+1;
//                 }
//                 else
//                 {
//                     response = "501 Invalid parameter\r\n";
//                     slave->send(response);
//                     return;
//                 }
//             }
//             //trim all space on the right
//             int len = strlen(toAddr);
//             int i=1;
//             while(*(toAddr+len-i)==' ')
//             {
//                 *(toAddr+len-i) = 0;
//                 i++;
//             }
//             // check email format
//             p = strchr(toAddr,'@');
//             if(p==NULL)
//             {
//                 response = "501 Invalid parameter\r\n";
//                 slave->send(response);
//                 return;
//             }
//             else
//             {
//                 char* q = strchr(p+1,'.');
//                 if(q==NULL)
//                 {
//                     response = "501 Invalid parameter\r\n";
//                     slave->send(response);
//                     return;
//                 }
//             }
//             // check whether user and domain name is valid or not
//             SMTPServerConfig* smtpConf = dynamic_cast<SMTPServerConfig*>(this->conf);
//             if(smtpConf->isValidEmailAccount(toAddr))
//             {
//                 string toAddress(toAddr);
//                 vector<string>::iterator it;
//                 it = find(info->toAddress.begin(),info->toAddress.end(),toAddress);
//                 if(it==info->toAddress.end())
//                     info->toAddress.push_back(toAddress);
//                 response = "250 Recipient \"" + toAddress + "\" OK...\r\n";
//                 slave->send(response);
//                 info->status = STATUS_TO;
//             }
//             else
//             {
//                 response = "504 Not local user\r\n";
//                 slave->send(response);
//             }
//         }
//     }
//     else
//     {
//         response = "501 Invalid parameter\r\n";
//         slave->send(response);
//     }

// }

// void SMTPSession::doRset(char* cmd_argv[], int cmd_argc)
// {
//     this->reset();
//     response = "250 OK\r\n";
//     slave->send(response);
// }

// void SMTPSession::doVrfy(char* cmd_argv[], int cmd_argc)
// {
//     if(info->status==STATUS_INIT)
//     {
//         response = "503 Bad sequence of commands\r\n";
//         slave->send(response);
//     }
//     else if(cmd_argc==2)
//     {
//         string reply;
//         SMTPAccount* acc  = (SMTPAccount*)conf->getAccount(cmd_argv[1]);
//         if(acc)
//         {
//             response = "220 User " + acc->getEmailAddress() + " OK\r\n";
//             slave->send(response);
//         }
//         else
//         {
//             response = "504 Unknown user\r\n";
//             slave->send(response);
//         }
//     }
//     else
//     {
//          response = "501 Invalid parameter\r\n";
//          slave->send(response);
//     }
// }
// void SMTPSession::saveEmail()
// {
//     vector<ofstream*> files;
//     string filename;
//     for(auto& x:info->toAddress){
//         filename = ".\\mail\\" + x + "\\" + createAlphabetDigitString(12) + ".eml";
//         ofstream* file = new ofstream(filename,ios::out|ios::binary);
//         files.push_back(file);
//     }
//     char buffer[1024];
//     int byte_recv = slave->recvLine(buffer, 1024);
//     bool done = false;
//     while(byte_recv>0 && !done)
//     {
//         if(byte_recv==3 && strncmp(buffer,".\r\n",3)==0) // end of email
//         {
//             done = true;
//             break;
//         }
//         else // ghi ra file
//         {
//              for(auto& f:files)
//              {
//                  f->write(buffer, byte_recv);
//              }
//              byte_recv = slave->recvLine(buffer, 1024);
//         }
//     }
//     if(done)
//     {
//         for(auto& f:files)
//         {
//             f->close();
//             delete f;
//         }
//         response = "250 Message accepted for delivery.\r\n";
//         slave->send(response);
//     }
//     else if(byte_recv==0)
//     {
//         cerr << "Peer reset connection\n";
//     } else if(byte_recv < 0)
//     {
//         cerr << "Socket error when receiving email\n";
//     }
// }

// void SMTPSession::doData(char* cmd_argv[], int cmd_argc)
// {
//     if(info->status!=STATUS_TO)
//     {
//         response = "503 Bad sequence of commands\r\n";
//         slave->send(response);
//     }
//     else
//     {
//         response = "354 Enter message. End with CRLF.CRLF...\r\n";
//         slave->send(response);
//         saveEmail();
//         reset();
//     }

// }

void FTPSession::doQuit(char* cmd_argv[], int cmd_argc)
{
    response = "221 Good bye\r\n";
    slave->send(response);
    quitSession = true;
}
void FTPSession::doUnknown(char* cmd_argv[], int cmd_argc)
{
    response = "500 Unknown command\r\n" ;
    slave->send(response);
}
void FTPSession::sendReply(const string& msg, bool append)
{
    if(append)
        response += msg;
    else
        response = msg;
    slave->send(msg);
}
//Bình thường một lệnh chỉ có một câu trả lời, nên gọi sendReply("530 ...") là đủ. 
// LIST thì khác: nó phải trả 150 trước, rồi gửi dữ liệu, rồi mới trả 226. 
//Vì vậy lần gọi thứ hai dùng append = true để response chứa cả hai dòng. 
//FTPServer đọc response này để ghi log sau mỗi lệnh.

void FTPSession::closeDataChannel()
{
    delete info->dataListener;   // ~Socket() dong cong
    info->dataListener = nullptr;
    info->clearPasvParam();
}
//uc16
void FTPSession::doPasv(char* cmd_argv[], int cmd_argc)
{
    if(!info->authenticated)    // tien dieu kien: client da dang nhap
    {
        sendReply("530 Please login with USER and PASS\r\n");
        return;
    }

    closeDataChannel();         // PASV lan truoc (neu co) bi huy

    string reply;
    try
    {
        info->dataListener = new TcpServerSocket();
        info->dataListener->setListen(0, 1);    // chon cong p ngau nhien (cong 0: he dieu hanh chon)
        unsigned short p = info->dataListener->getLocalPort();

        // Dia chi server: dia chi cuc bo cua kenh dieu khien, chinh la dia chi client da dung de toi server
        string ip = slave->getLocalAddress();

        info->setPasvParam(ip, p);              // tinh p1, p2 va luu vao FTPSessionInfo

        const PasvParams& pp = info->pasvParams;
        std::replace(ip.begin(), ip.end(), '.', ',');
        reply = "227 Entering Passive Mode (" + ip + "," +
                std::to_string(pp.p1) + "," + std::to_string(pp.p2) + ")\r\n";
    }
    catch(SocketException& e)
    {
        cerr << e.what() << endl;
        closeDataChannel();
        reply = "425 Can't open data connection\r\n";
    }
    sendReply(reply);   // ngoai try: loi gui qua kenh dieu khien se do startNewSession xu ly
}
//uc19
void FTPSession::doList(char* cmd_argv[], int cmd_argc)
{
    FTPServerConfig* cfg = getServerConfig();

    if(!info->authenticated)
    {
        sendReply("530 Please login with USER and PASS\r\n");
        return;
    }
    if(!cfg->authorize(info->getUsername(), false))     // quyen doc
    {
        closeDataChannel();
        sendReply("550 Permission denied\r\n");
        return;
    }
    // Tien dieu kien: da PASV, thong tin ket noi du lieu da duoc luu trong phien
    if(!info->pasvParams.valid || info->dataListener == nullptr)
    {
        sendReply("425 Use PASV first\r\n");
        return;
    }

    // Lay duong dan; bo qua tuy chon dau lenh kieu "-a", "-l" ma client hay gui
    string arg;
    for(int i = 1; i < cmd_argc; i++)
    {
        if(arg.empty() && cmd_argv[i][0] == '-')
            continue;
        if(!arg.empty())
            arg += ' ';
        arg += cmd_argv[i];
    }

    // Chuan bi du lieu truoc khi tra 150 de bao loi som (550) neu co van de
    fs::path real;
    string virt;
    string listing;
    if(!cfg->resolvePath(info->currDir, arg, real, virt) || !cfg->dirExisted(real))
    {
        closeDataChannel();
        sendReply("550 No such file or directory\r\n");
        return;
    }
    if(!cfg->listDirectory(real, listing))
    {
        closeDataChannel();
        sendReply("550 Can't read directory\r\n");
        return;
    }

    sendReply("150 Here comes the directory listing\r\n");

    string result;
    try
    {
        std::unique_ptr<TcpSocket> data(info->dataListener->accept(DATA_ACCEPT_TIMEOUT));
        if(!data)
        {
            result = "425 Can't open data connection (timeout)\r\n";
        }
        // Chi nhan ket noi du lieu tu cung may voi kenh dieu khien (tranh bi nguoi la chen vao)
        else if(data->getRemoteIPv4Address() != slave->getRemoteIPv4Address())
        {
            result = "425 Can't open data connection\r\n";
        }
        else
        {
            data->send(listing);
            result = "226 Directory send OK\r\n";
        }
    }   // data bi huy o day => ket noi du lieu dong truoc khi gui 226
    catch(SocketException& e)
    {
        cerr << e.what() << endl;
        result = "426 Connection closed; transfer aborted\r\n";
    }

    closeDataChannel();             // dong ket noi PASV; moi PASV chi dung cho mot lan truyen
    sendReply(result, true);
}

// Ghep cac tham so tu vi tri 1 tro di thanh mot xau (ten thu muc co the chua dau cach)
static string joinArgs(char* cmd_argv[], int cmd_argc)
{
    string arg;
    for(int i = 1; i < cmd_argc; i++)
    {
        if(i > 1)
            arg += ' ';
        arg += cmd_argv[i];
    }
    return arg;
}

//uc 17  MKD <ten thu muc>: tao thu muc moi 
void FTPSession::doMkd(char* cmd_argv[], int cmd_argc)
{
    FTPServerConfig* cfg = getServerConfig();

    if(!info->authenticated)
    {
        sendReply("530 Please login with USER and PASS\r\n");
        return;
    }
    if(cmd_argc < 2)                                    // 3a: sai cu phap
    {
        sendReply("501 Invalid parameter\r\n");
        return;
    }
    if(!cfg->authorize(info->getUsername(), true))      // 4a: khong du quyen ghi
    {
        sendReply("550 Permission denied\r\n");
        return;
    }
    string arg = joinArgs(cmd_argv, cmd_argc);
    fs::path real;
    string virt;
    if(!cfg->resolvePath(info->currDir, arg, real, virt) || virt == "/")
    {
        sendReply("550 Invalid directory name\r\n");
        return;
    }
    if(cfg->dirExisted(real))                           // 5a: da ton tai
    {
        sendReply("550 Directory already exists\r\n");
        return;
    }
    if(!cfg->createFolder(real))
    {
        sendReply("550 Failed to create directory\r\n");
        return;
    }
    // Theo RFC 959: dau " trong ten phai viet doi thanh ""
    string quoted;
    for(char c : virt)
    {
        if(c == '"')
            quoted += '"';
        quoted += c;
    }
    sendReply("257 \"" + quoted + "\" directory created\r\n");
}

// uc 18 CWD: doi thu muc lam viec cua phien 
void FTPSession::doCwd(char* cmd_argv[], int cmd_argc)
{
    FTPServerConfig* cfg = getServerConfig();

    if(!info->authenticated)
    {
        sendReply("530 Please login with USER and PASS\r\n");
        return;
    }
    if(cmd_argc < 2)
    {
        sendReply("501 Invalid parameter\r\n");
        return;
    }
    string arg = joinArgs(cmd_argv, cmd_argc);
    fs::path real;
    string virt;
    if(!cfg->resolvePath(info->currDir, arg, real, virt) || !cfg->folderExisted(real))
    {
        sendReply("550 No such directory\r\n");         // 4a: khong ton tai
        return;
    }
    info->setCurrDir(virt);
    sendReply("250 Directory successfully changed\r\n");
}


// uc21 DELE <ten tep>: xoa mot tep 
void FTPSession::doDele(char* cmd_argv[], int cmd_argc)
{
    FTPServerConfig* cfg = getServerConfig();

    if(!info->authenticated)
    {
        sendReply("530 Please login with USER and PASS\r\n");
        return;
    }
    if(cmd_argc < 2)
    {
        sendReply("501 Invalid parameter\r\n");
        return;
    }
    if(!cfg->authorize(info->getUsername(), true))      // can quyen ghi
    {
        sendReply("550 Permission denied\r\n");
        return;
    }
    string arg = joinArgs(cmd_argv, cmd_argc);
    fs::path real;
    string virt;
    // Chi xoa tep thuong: thu muc, hoac duong dan khong ton tai deu bao "File unavailable"
    if(!cfg->resolvePath(info->currDir, arg, real, virt) || !cfg->fileExisted(real))
    {
        sendReply("550 File unavailable\r\n");
        return;
    }
    if(!cfg->deleteFile(real))
    {
        sendReply("550 Failed to delete file\r\n");
        return;
    }
    sendReply("250 File deleted successfully\r\n");
}

// uc20  STOR <ten tep>: nhan tep tu client qua kenh du lieu PASV va ghi len server 
void FTPSession::doStor(char* cmd_argv[], int cmd_argc)
{
    FTPServerConfig* cfg = getServerConfig();

    if(!info->authenticated)
    {
        sendReply("530 Please login with USER and PASS\r\n");
        return;
    }
    if(!cfg->authorize(info->getUsername(), true))      // can quyen ghi
    {
        closeDataChannel();
        sendReply("550 Permission denied\r\n");
        return;
    }
    if(cmd_argc < 2)
    {
        closeDataChannel();
        sendReply("501 Invalid parameter\r\n");
        return;
    }
    if(!info->pasvParams.valid || info->dataListener == nullptr)
    {
        sendReply("425 Use PASV first\r\n");
        return;
    }

    string arg = joinArgs(cmd_argv, cmd_argc);
    fs::path real;
    string virt;
    std::ofstream out;
    // Mo tep truoc khi tra 150 de bao loi som (550) neu khong ghi duoc
    if(!cfg->resolvePath(info->currDir, arg, real, virt) || virt == "/"
       || !cfg->openForStore(real, out))
    {
        closeDataChannel();
        sendReply("550 Can't create file\r\n");
        return;
    }

    sendReply("150 Ok to send data\r\n");

    string result;
    bool ok = false;
    try
    {
        std::unique_ptr<TcpSocket> data(info->dataListener->accept(DATA_ACCEPT_TIMEOUT));
        if(!data)
        {
            result = "425 Can't open data connection (timeout)\r\n";
        }
        else if(data->getRemoteIPv4Address() != slave->getRemoteIPv4Address())
        {
            result = "425 Can't open data connection\r\n";
        }
        else
        {
            char buf[4096];
            int n;
            // recv tra 0 khi client dong ket noi du lieu = het tep
            while((n = data->recv(buf, sizeof(buf))) > 0)
            {
                out.write(buf, n);
                if(!out)
                    break;
            }
            out.flush();
            if(out)
            {
                ok = true;
                result = "226 Transfer complete\r\n";
            }
            else
                result = "451 Failed to write file\r\n";
        }
    }
    catch(SocketException& e)
    {
        cerr << e.what() << endl;
        result = "426 Connection closed; transfer aborted\r\n";
    }

    out.close();
    if(!ok)
    {
        std::error_code ec;
        fs::remove(real, ec);       // bo tep ghi do dang
    }
    closeDataChannel();
    sendReply(result, true);
}

//tung tung tung sahur 