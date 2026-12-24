#include <stdlib.h>
#include <termios.h>
#include<unistd.h>
#include <ctype.h>
#include <stdio.h>
#include <errno.h>
#include <sys/ioctl.h>

#define CTRL_KEY(X) ((X)&(0X1F))


struct editorconfig {
  int screenrows;
  int screencolumns;
  struct termios org_termios;
};

struct editorconfig E;

void die(const char *s){
write(STDOUT_FILENO,"\x1b[2J",4);
write(STDOUT_FILENO,"\x1b[H",3);
perror(s);
exit(1);
}

void exitraw(){
  if(tcsetattr(STDIN_FILENO,TCSAFLUSH,&E.org_termios)==-1) die("setattr");
}

void makeraw(){
  struct termios a;
  if (tcgetattr(STDIN_FILENO,&a)==-1)
  die("getattr");
  E.org_termios=a;
  a.c_oflag &= ~(OPOST);
  a.c_cflag |= (CS8);
  a.c_iflag &= ~(ISTRIP | BRKINT | INPCK |IXON | ICRNL);
  a.c_lflag &=~(ECHO | ICANON | ISIG | IEXTEN);
  a.c_cc[VMIN]=0;
  a.c_cc[VTIME]=1; 
  atexit(exitraw);
  if(tcsetattr(STDIN_FILENO,TCSAFLUSH,&a)==-1) die("setattr");
}

char Readkey(){
  char c;
  int nread;
  while((nread=read(STDIN_FILENO, &c,1))!=1){
    if (nread==-1 && errno!=EAGAIN) die("read");
  }
  return c;
}

void processkey(){
  char c=Readkey();
  switch (c){
    case CTRL_KEY('q'):
      write(STDOUT_FILENO,"\x1b[2J",4);
      write(STDOUT_FILENO,"\x1b[H",3);
      exit(0);
      break;
  }
}

void drawcolumns(){
  for (int y=0;y<E.screenrows;y++){
    write(STDOUT_FILENO,"~\r\n",3);
  }
}


void Refreshscreen(){
  write(STDOUT_FILENO,"\x1b[2J",4);
  write(STDOUT_FILENO,"\x1b[H",3);
  drawcolumns();
  write(STDOUT_FILENO,"\x1b[H",3);

}
int getcursor_position(){
 char buf[32];
 unsigned int i=0;
  if(write(STDIN_FILENO,"\x1b[6n",4)!=4) return -1;
  
  while(i< sizeof(buf)-1){
    if(read(STDIN_FILENO,&buf[i],1)!=1) break;
    if(buf[i]=='R') break;
    i++;
}
buf[i]='\0';
printf("\r\n&buf[1]: '%s'\r\n", &buf[1]);
Readkey();
return -1;
}

 int getwindowsize(int* rows, int* columns){
  struct winsize ws;
  if (1 || ioctl(STDOUT_FILENO,TIOCGWINSZ,&ws)==-1 || ws.ws_col==0) {
    if (write(STDOUT_FILENO,"\x1b[999C\x1b[999B",12) !=12) return -1;
    Readkey();
    return getcursor_position();
  }
  else{
  *columns = ws.ws_col;
  *rows=ws.ws_row;
  return 0;
 }
}
void initEditor(){
  if(getwindowsize(&E.screenrows,&E.screencolumns)==-1) die("initEditor");
}


int main(){
  makeraw();
  initEditor();
  while(1){
    Refreshscreen();
    processkey();
}
return 0;
}