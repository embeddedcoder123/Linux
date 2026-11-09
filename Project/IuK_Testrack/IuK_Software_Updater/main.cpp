#if defined(UNICODE) && !defined(_UNICODE)
    #define _UNICODE
#elif defined(_UNICODE) && !defined(UNICODE)
    #define UNICODE
#endif

#include <tchar.h>
#include <winsock2.h>
#include <windows.h>
#include <commctrl.h>
#include <Shlobj.h>
#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include <process.h>
#include <fstream>
#include <sys/stat.h>

#define LIBSSH_STATIC 1
#include <libssh/libssh.h>

using namespace std;

/*  Declare Windows procedure  */
LRESULT CALLBACK WindowProcedure (HWND, UINT, WPARAM, LPARAM);

struct UpdateParams {
    char file[500];
    char host[500];
    char port[500];
    char login[500];
    char pass[500];
};
UpdateParams update_params;

static HFONT s_hFont = NULL;

/*  Make the class name into a global variable  */
TCHAR szClassName[ ] = _T("CodeBlocksWindowsApp");
HWND FolderTextBox, HostTextBox, PortTextBox, SSHLoginTextBox, SSHPassTextBox;
HWND PickFolderButton, hButton;
HWND hWndStatusBar;
HWND hImageView;
HBITMAP hImage;

#define ID_PICKFOLDER 3
#define ID_UPDATE 2

int WINAPI WinMain (HINSTANCE hThisInstance,
                     HINSTANCE hPrevInstance,
                     LPSTR lpszArgument,
                     int nCmdShow)
{
    HWND hwnd;               /* This is the handle for our window */
    MSG messages;            /* Here messages to the application are saved */
    WNDCLASSEX wincl;        /* Data structure for the windowclass */

    /* The Window structure */
    wincl.hInstance = hThisInstance;
    wincl.lpszClassName = szClassName;
    wincl.lpfnWndProc = WindowProcedure;      /* This function is called by windows */
    wincl.style = CS_DBLCLKS;                 /* Catch double-clicks */
    wincl.cbSize = sizeof (WNDCLASSEX);

    /* Use default icon and mouse-pointer */
    //wincl.hIcon = LoadIcon (NULL, IDI_APPLICATION);
    //wincl.hIconSm = LoadIcon (NULL, IDI_APPLICATION);

    HANDLE hIcon = LoadImage(0, _T("./favicon.ico"), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE | LR_LOADFROMFILE);

    wincl.hIcon = (HICON) hIcon; //LoadIcon (NULL, IDI_APPLICATION);
    wincl.hIconSm = (HICON) hIcon;

    wincl.hCursor = LoadCursor (NULL, IDC_ARROW);
    wincl.lpszMenuName = NULL;                 /* No menu */
    wincl.cbClsExtra = 0;                      /* No extra bytes after the window class */
    wincl.cbWndExtra = 0;                      /* structure or the window instance */

    wincl.hbrBackground = // = CreateSolidBrush(RGB(255, 255, 255)); //(HBRUSH) COLOR_BACKGROUND;

    CreatePatternBrush((HBITMAP)LoadImage(NULL, TEXT("./background.bmp"), IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE));
    /* Register the window class, and if it fails quit the program */
    if (!RegisterClassEx (&wincl))
        return 0;

    /* The class is registered, let's create the program*/
    hwnd = CreateWindowEx (
           0,                   /* Extended possibilites for variation */
           szClassName,         /* Classname */
           _T("IuK Micro Services Software Update"),       /* Title Text */
           WS_OVERLAPPEDWINDOW, /* default window */
           CW_USEDEFAULT,       /* Windows decides the position */
           CW_USEDEFAULT,       /* where the window ends up on the screen */
           544,                 /* The programs width */
           375,                 /* and height in pixels */
           HWND_DESKTOP,        /* The window is a child-window to desktop */
           NULL,                /* No menu */
           hThisInstance,       /* Program Instance handler */
           NULL                 /* No Window Creation data */
           );

     //dwStyle=(WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX);
    SetWindowLong(hwnd, GWL_STYLE, (WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX)); //GetWindowLong(hwnd, GWL_STYLE) & ~WS_MAXIMIZEBOX

    hButton =          CreateWindowEx(WS_EX_CLIENTEDGE, TEXT("BUTTON"), TEXT("Update"), WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 430, 280, 90, 25, hwnd, (HMENU) ID_UPDATE, GetModuleHandle(NULL), NULL);
    PickFolderButton = CreateWindowEx(WS_EX_CLIENTEDGE, TEXT("BUTTON"), TEXT("Select"), WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 430, 30, 90, 23, hwnd, (HMENU) ID_PICKFOLDER, GetModuleHandle(NULL), NULL);

    //CreateStatusWindow(WS_CHILD | WS_VISIBLE, _T("Ready"), hwnd, 9000);

    const TCHAR* fontName = _T("Verdana");
            const long nFontSize = 8;

            HDC hdc = GetDC(hwnd);

            LOGFONT logFont = {0};
            logFont.lfHeight = -MulDiv(nFontSize, GetDeviceCaps(hdc, LOGPIXELSY), 72);
            logFont.lfWeight = FW_BOLD;
            _tcscpy_s(logFont.lfFaceName, fontName);

            s_hFont = CreateFontIndirect(&logFont);

            ReleaseDC(hwnd, hdc);

    /* Make the window visible on the screen */
    ShowWindow (hwnd, nCmdShow);

    SendMessage(hButton, WM_SETFONT, (WPARAM)s_hFont, (LPARAM)MAKELONG(TRUE, 0));
    SendMessage(PickFolderButton, WM_SETFONT, (WPARAM)s_hFont, (LPARAM)MAKELONG(TRUE, 0));

    /* Run the message loop. It will run until GetMessage() returns 0 */
    while (GetMessage (&messages, NULL, 0, 0))
    {
        /* Translate virtual-key messages into character messages */
        TranslateMessage(&messages);
        /* Send message to WindowProcedure */
        DispatchMessage(&messages);
    }

    /* The program return-value is 0 - The value that PostQuitMessage() gave */
    return messages.wParam;
}

int send_update(ssh_session session)
{
    int rc;
    ssh_scp scp;
    char str[300];

    scp = ssh_scp_new(session, SSH_SCP_WRITE, "/IuK/bin");
    if (scp == NULL)
    {
        sprintf(str, "%s", ssh_get_error(session));
        SendMessage(hWndStatusBar, WM_SETTEXT, 0,(LPARAM)str);
        Sleep(2000);
        return SSH_ERROR;
    }

    rc = ssh_scp_init(scp);
    if (rc != SSH_OK)
    {
        sprintf(str, "%s", ssh_get_error(session));
        SendMessage(hWndStatusBar, WM_SETTEXT,0,(LPARAM)str);
        ssh_scp_free(scp);
        Sleep(2000);
        return rc;
    }

    char *buffer;

    std::ifstream infile;
    try {
        infile.open(update_params.file, std::ios::binary);
    } catch (...) {
        return -1;
    }
    infile.seekg(0, std::ios::end);
    size_t file_size_in_byte = infile.tellg();

    buffer = new char[file_size_in_byte];
    infile.seekg(0, std::ios::beg);
    infile.read(buffer, file_size_in_byte);
    infile.close();

    char sizeinfo[50];
    memset(sizeinfo,0,50);
    sprintf(sizeinfo,"File size: %llu", file_size_in_byte);
    SendMessage(hWndStatusBar, WM_SETTEXT,0,(LPARAM)sizeinfo);
    rc = ssh_scp_push_file(scp, "update.zip", file_size_in_byte, S_IRWXU);
    if (rc != SSH_OK)
    {
        sprintf(str, "Can't open remote file: %s", ssh_get_error(session));
        SendMessage(hWndStatusBar, WM_SETTEXT,0,(LPARAM)str);
        ssh_scp_free(scp);
        Sleep(2000);
        return rc;
    }

    rc = ssh_scp_write(scp, buffer, file_size_in_byte);
    if (rc != SSH_OK)
    {
        sprintf(str, "%s", ssh_get_error(session));
        SendMessage(hWndStatusBar, WM_SETTEXT,0,(LPARAM)str);
        ssh_scp_free(scp);
        Sleep(2000);
        return rc;
    }

    sprintf(str, "Sent successfully.");
    SendMessage(hWndStatusBar, WM_SETTEXT,0,(LPARAM)str);
    Sleep(2000);

    ssh_scp_close(scp);
    ssh_scp_free(scp);
    return SSH_OK;
}

int send_command(ssh_session session, const char *cmd)
{
    ssh_channel channel;
    int rc;
    char buffer[2560];
    int nbytes;

    channel = ssh_channel_new(session);
    if (channel == NULL)
        return SSH_ERROR;

    rc = ssh_channel_open_session(channel);
    if (rc != SSH_OK)
    {
        ssh_channel_free(channel);
        return rc;
    }

    rc = ssh_channel_request_exec(channel, cmd);
    if (rc != SSH_OK)
    {
        ssh_channel_close(channel);
        ssh_channel_free(channel);
        return rc;
    }

    nbytes = ssh_channel_read(channel, buffer, sizeof(buffer), 0);
    while (nbytes > 0)
    {
        nbytes = ssh_channel_read(channel, buffer, sizeof(buffer), 0);
    }

    Sleep(2000);

    ssh_channel_send_eof(channel);
    ssh_channel_close(channel);
    ssh_channel_free(channel);

    return SSH_OK;
}

int update_file_size()
{
    int size = 0;
    streampos begin, end;
    ifstream inputFile(update_params.file, ios::binary);
    begin = inputFile.tellg();
    inputFile.seekg(0, ios::end);
    end = inputFile.tellg();
    inputFile.close();
    return size;
}

unsigned int update_pi(void *)
{
    // Disable button:
    SetWindowLong(hButton, GWL_STYLE, WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON | WS_DISABLED);

    char str[300];
    ssh_session my_ssh_session;
    int rc;

    sprintf(str,"Connecting to %s:%s...", update_params.host, update_params.port);
    SendMessage(hWndStatusBar, WM_SETTEXT,0,(LPARAM)str);

    // Open session and set options
    my_ssh_session = ssh_new();
    if (my_ssh_session == NULL) {
        sprintf(str,"Error! Couldn't create SSH session.");
        SendMessage(hWndStatusBar, WM_SETTEXT,0,(LPARAM)str);
    } else {
        int port = atoi(update_params.port);
        ssh_options_set(my_ssh_session, SSH_OPTIONS_HOST, update_params.host);
        ssh_options_set(my_ssh_session, SSH_OPTIONS_PORT, &port);

        // Connect to server
        rc = ssh_connect(my_ssh_session);
        if (rc != SSH_OK)
        {
            sprintf(str, "%s", ssh_get_error(my_ssh_session));
            SendMessage(hWndStatusBar, WM_SETTEXT,0,(LPARAM)str);
        } else {
            // Authenticate ourselves
            rc = ssh_userauth_password(my_ssh_session, update_params.login, update_params.pass);
            if (rc != SSH_AUTH_SUCCESS)
            {
                sprintf(str, "%s", ssh_get_error(my_ssh_session));
                SendMessage(hWndStatusBar, WM_SETTEXT,0,(LPARAM)str);
                Sleep(1000);
            } else {
                sprintf(str, "Connected!");
                SendMessage(hWndStatusBar, WM_SETTEXT,0,(LPARAM)str);
                Sleep(1000);

                rc = send_update(my_ssh_session);
                if (rc != SSH_OK)
                {
                    sprintf(str, "Failed to send files to remote!");
                    SendMessage(hWndStatusBar, WM_SETTEXT,0,(LPARAM)str);
                } else {
                    sprintf(str, "Deploying...");
                    SendMessage(hWndStatusBar, WM_SETTEXT,0,(LPARAM)str);
                    Sleep(1000);
                    rc = send_command(my_ssh_session, "cd /IuK/bin && sudo chmod 755 update.zip && sudo unzip -o update.zip");
                    sprintf(str, "Rebooting remote...");
                    SendMessage(hWndStatusBar, WM_SETTEXT,0,(LPARAM)str);
                    rc = send_command(my_ssh_session, "sudo reboot");
                    Sleep(1000);
                }
            }
        }
    }
    ssh_disconnect(my_ssh_session);
    ssh_free(my_ssh_session);

    sprintf(str, "Ready.");
    SendMessage(hWndStatusBar, WM_SETTEXT,0,(LPARAM)str);

    // enable button IDC_BUTTON1 in dialog hDialog
    SetWindowLong(hButton, GWL_STYLE, WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON);
    return 0;
}

static int CALLBACK BrowseCallbackProc(HWND hwnd,UINT uMsg, LPARAM lParam, LPARAM lpData)
{
    if(uMsg == BFFM_INITIALIZED)
    {
        SetWindowTextA(FolderTextBox,(const char *) lpData);
    }

    return 0;
}

void BrowseFolder(char* saved_path)
{
    TCHAR path[MAX_PATH];

    const char * path_param = saved_path;

    BROWSEINFO bi = { 0 };
    bi.lpszTitle  = ("Browse for folder...");
    bi.ulFlags    = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    bi.lpfn       = BrowseCallbackProc;
    bi.lParam     = (LPARAM) path_param;

    LPITEMIDLIST pidl = SHBrowseForFolder ( &bi );

    if ( pidl != 0 )
    {
        //get the name of the folder and put it in path
        SHGetPathFromIDList ( pidl, path );

        //free memory used
        IMalloc * imalloc = 0;
        if ( SUCCEEDED( SHGetMalloc ( &imalloc )) )
        {
            imalloc->Free ( pidl );
            imalloc->Release ( );
        }
        SendMessage(FolderTextBox, WM_SETTEXT,0,(LPARAM)path);
    }
}

void BrowseFile(HWND hwnd)
{
    OPENFILENAME ofn;       // common dialog box structure
    TCHAR szFile[260] = { 0 };       // if using TCHAR macros

    // Initialize OPENFILENAME
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.lpstrFilter = _T("Zip files\0*.zip\0";);
    ofn.nFilterIndex = 1;
    ofn.lpstrFileTitle = NULL;
    ofn.nMaxFileTitle = 0;
    ofn.lpstrInitialDir = NULL;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

    if (GetOpenFileName(&ofn) == TRUE)
    {
        SendMessage(FolderTextBox, WM_SETTEXT,0,(LPARAM)ofn.lpstrFile);
    }
}
/*  This function is called by the Windows function DispatchMessage()  */

LRESULT CALLBACK WindowProcedure (HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)                  /* handle the messages */
    {
        case WM_PAINT:
            {
                char folder_text[] = "Update package file path:";
                char host_text[] = "Host address:";
                char port_text[] = "SSH port:";
                //char login_text[] = "SSH Login (super user):";
                //char pass_text[] = "SSH Pass:";

                PAINTSTRUCT ps;
                HDC hdc = BeginPaint(hwnd, &ps);
                SetBkMode(hdc, TRANSPARENT);

                TextOut(hdc,10,10,folder_text,strlen(folder_text));
                TextOut(hdc,10,60,host_text,strlen(host_text));
                TextOut(hdc,10,110,port_text,strlen(port_text));
                //TextOut(hdc,10,160,login_text,strlen(login_text));
                //TextOut(hdc,10,210,pass_text,strlen(pass_text));
            }
            break;

        case WM_CREATE:
        {
            hWndStatusBar = CreateWindowEx(
                0,
                STATUSCLASSNAME,
                NULL,
                WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
                0,
                0,
                0,
                0,
                hwnd,
                NULL,
                GetModuleHandle(NULL)/*(HINSTANCE) GetWindowLong(hwnd, GWL_STYLE)*/,
                NULL);

                memset(&update_params,0x00,sizeof(update_params));
                FolderTextBox = CreateWindow("EDIT",
                                       "",
                                       WS_BORDER | WS_CHILD | WS_VISIBLE,
                                       10, 30, 419, 21,
                                       hwnd, (HMENU) 1, NULL, NULL);

                HostTextBox = CreateWindow("EDIT",
                                       "stg3-sys-cmbmw8.p3-group.com",
                                       WS_BORDER | WS_CHILD | WS_VISIBLE,
                                       10, 80, 290, 21,
                                       hwnd, (HMENU) 1, NULL, NULL);

                PortTextBox = CreateWindow("EDIT",
                                       "22",
                                       WS_BORDER | WS_CHILD | WS_VISIBLE,
                                       10, 130, 90, 21,
                                       hwnd, (HMENU) 1, NULL, NULL);

                /*SSHLoginTextBox = CreateWindow("EDIT",
                                       "root",
                                       WS_BORDER | WS_CHILD | WS_VISIBLE,
                                       10, 180, 200, 21,
                                       hwnd, (HMENU) 1, NULL, NULL);

                SSHPassTextBox = CreateWindow("EDIT",
                                       "",
                                       WS_BORDER | WS_CHILD | WS_VISIBLE,
                                       10, 230, 200, 21,
                                       hwnd, (HMENU) 1, NULL, NULL);*/


                SendMessage(hWndStatusBar, WM_SETTEXT,0,(LPARAM)"Ready.");
            }
            break;

        case WM_COMMAND:
            if (LOWORD(wParam) == ID_PICKFOLDER) {
                BrowseFile(hwnd);
            }
            if (LOWORD(wParam) == ID_UPDATE) {
                GetWindowTextA(FolderTextBox,update_params.file,500);
                GetWindowTextA(HostTextBox,update_params.host,500);
                GetWindowTextA(PortTextBox,update_params.port,500);
                //GetWindowTextA(SSHLoginTextBox,update_params.login,500);
                //GetWindowTextA(SSHPassTextBox,update_params.pass,500);
                sprintf(update_params.login,"root");
                sprintf(update_params.pass,"SoftwareUpdater6701#"); // The client shouldn't know this pass.
                unsigned int threadID;
                if (strlen(update_params.file) != 0)
                {
                    _beginthreadex(NULL, 0, &update_pi, NULL, 0, &threadID );
                } else {
                    SendMessage(hWndStatusBar, WM_SETTEXT,0,(LPARAM)"Please choose file first.");
                }
            }
            break;
        case WM_DESTROY:
            PostQuitMessage (0);       /* send a WM_QUIT to the message queue */
            break;
        default:                      /* for messages that we don't deal with */
            return DefWindowProc (hwnd, message, wParam, lParam);
    }

    return 0;
}
