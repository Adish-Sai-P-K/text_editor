#include <stdlib.h>
#include <termios.h>
#include<unistd.h>
#include <ctype.h>
#include <stdio.h>
#include <errno.h>
#include <sys/ioctl.h>
#include<string.h>

#define VERSION "0.0.1"
#define CTRL_KEY(X) ((X)&(0X1F))
#define ABUF_INIT {NULL,0}
enum editorKey {
  ARROW_LEFT = 1000,
  ARROW_RIGHT ,
  ARROW_UP ,
  ARROW_DOWN,
  DEL_KEY,
  HOME_KEY,
  END_KEY,
  PAGE_UP,
  PAGE_DOWN
};

struct editorconfig {
  int cx;
  int cy;
  int screenrows;
  int screencolumns;
  struct termios org_termios;
};

struct editorconfig E;

struct abuf{
  char *b;
  int len;
};

void abAppend(struct abuf* ab,const char *s,int len){
char* new=realloc(ab->b,len+ab->len);
if(new==NULL) return;
memcpy(new+ab->len,s,len);
ab->b=new;
ab->len+=len;
}

void abfree(struct abuf * ab){
  free(ab->b);
}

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

int Readkey(){
  char c;
  int nread;
  while((nread=read(STDIN_FILENO, &c,1))!=1){
    if (nread==-1 && errno!=EAGAIN) die("read");}
    if (c=='\x1b'){
    char seq[3];
    if(read(STDIN_FILENO,&seq[0],1)!=1) return '\x1b';
    if(read(STDIN_FILENO,&seq[1],1)!=1) return '\x1b';
    if (seq[0]=='['){

      if (seq[1]>='0'&& seq[1]<='9'){
        if(read(STDIN_FILENO,&seq[2],1)!=1) return '\x1b';
        if (seq[2]=='~'){
          switch (seq[1]){
            case '1':return HOME_KEY;
            case '3':return DEL_KEY;
            case '4':return END_KEY;
            case '5': return PAGE_UP;
            case '6': return PAGE_DOWN;
            case '7':return HOME_KEY;
            case '8':return END_KEY;
          }
        }
      } 
          
     else{
      switch (seq[1]){
        case 'A': return ARROW_UP;
        case 'B': return ARROW_DOWN;
        case 'C': return ARROW_RIGHT;
        case 'D': return ARROW_LEFT;
        case 'H': return HOME_KEY;
        case 'F': return END_KEY;


      }

      }
    }
    else if(seq[0]=='O'){
      switch (seq[1]){
        case 'F': return END_KEY;
        case 'H': return HOME_KEY;
      }
    }
    return ('\x1b');
  }
  else{
  return c;
}
  }

void movecursor(int key){
  switch (key){
    case ARROW_DOWN:
    if(E.cy!=E.screenrows-1) {E.cy++;}
    break;
    case ARROW_UP:
    if(E.cy!=0) {E.cy--;}
    break;
    case ARROW_LEFT:
     if(E.cx!=0){ E.cx--;}
    break;
    case ARROW_RIGHT:
     if(E.cx!=E.screencolumns-1) {E.cx++;}
    break;
  }
}



void processkey(){
  int c=Readkey();
  switch (c){
    case CTRL_KEY('q'):
      write(STDOUT_FILENO,"\x1b[2J",4);
      write(STDOUT_FILENO,"\x1b[H",3);
      exit(0);
      break;
    case HOME_KEY:
     E.cx=0;
     break;
    case END_KEY:
     E.cx=E.screencolumns-1;
     break;
    case (PAGE_UP):
    case(PAGE_DOWN):{
    int times = E.screenrows;
    while(times--)
      movecursor(c==PAGE_UP? ARROW_UP : ARROW_DOWN);
    }
    break;

    case ARROW_UP:
    case ARROW_DOWN:
    case ARROW_LEFT:
    case ARROW_RIGHT:
      movecursor(c);
      break;
  }
}

void drawcolumns(struct abuf *ab){
  int y;
  for (y=0;y<E.screenrows;y++){
    if (y== E.screenrows/3){
      char welcom[80];
      int welcomn=snprintf(welcom,sizeof(welcom),"Kilo editor -- version %s", VERSION);
    if (welcomn>E.screencolumns) welcomn=E.screencolumns;
    int padding=(E.screencolumns-welcomn)/2;
    if(padding){
      abAppend(ab,"~",1);
      padding --;
    }
    while(padding--) abAppend(ab," ",1);
    abAppend(ab,welcom,welcomn);}
    else{
    abAppend(ab,"~",1);
    }
    abAppend(ab,"\x1b[K", 3);
    if (y<E.screenrows-1){
    abAppend(ab,"\r\n",2);

  }
}
}


void Refreshscreen(){
  struct abuf ab= ABUF_INIT;
  abAppend(&ab, "\x1b[?25l", 6);
  abAppend(&ab,"\x1b[H",3);

  drawcolumns(&ab);

  char buf[32];
  snprintf(buf,sizeof(buf),"\x1b[%d;%dH",E.cy+1,E.cx+1);
  abAppend(&ab,buf,strlen(buf));
  abAppend(&ab, "\x1b[?25h", 6);

  write(STDOUT_FILENO,ab.b,ab.len);
  abfree(&ab);
}
int getcursor_position(int *rows, int *cols){
 char buf[32];
 unsigned int i=0;
  if(write(STDIN_FILENO,"\x1b[6n",4)!=4) return -1;
  
  while(i< sizeof(buf)-1){
    if(read(STDIN_FILENO,&buf[i],1)!=1) break;
    if(buf[i]=='R') break;
    i++;
}
buf[i]='\0';
if (buf[0]!='\x1b' || buf[1]!='[') return -1;
if (sscanf(&buf[2],"%d;%d",rows,cols)!=2) return -1;

Readkey();
return 0;
}

 int getwindowsize(int* rows, int* columns){
  struct winsize ws;
  if (ioctl(STDOUT_FILENO,TIOCGWINSZ,&ws)==-1 || ws.ws_col==0) {
    if (write(STDOUT_FILENO,"\x1b[999C\x1b[999B",12) !=12) return -1;
    Readkey();
    return getcursor_position(rows,columns);
  }
  else{
  *columns = ws.ws_col;
  *rows=ws.ws_row;
  return 0;
 }
}
void initEditor(){
  E.cx=0;
  E.cy=0;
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