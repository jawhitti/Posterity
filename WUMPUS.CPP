#define STRICT
#define WIN31
#define _CLASSDLL
#include <owl.h>
#include <stdlib.h>
#include <time.h>
#include "wumpus.hpp"

typedef struct Location
	{
	int X;
	int Y;
	int From;
	};

typedef struct Square
	{
	HBITMAP Bitmap;
	int Attr;
    };

class TMyApp : public TApplication
{
  public:
  TMyApp(LPSTR Aname, HINSTANCE hInstance, HINSTANCE hPrevInstance,
	 LPSTR lpCmdLine, int nCmdShow)
	 : TApplication(Aname, hInstance, hPrevInstance, lpCmdLine, nCmdShow){};
    virtual void InitInstance();
	virtual void InitMainWindow();

};

class TMyWindow : public TWindow
	{
	public :

	HBITMAP Cell, RightHanded, LeftHanded,NtoE,NtoW,StoE,StoW,
		    Hero,Wumpus,Bloodspot,Gray,SlimePit,GreenCell,GreenBlood;
	struct Location Here;
	struct Square Board[CELLSX][CELLSY];
    unsigned int Status;

	TMyWindow(PTWindowsObject AParent, LPSTR ATitle);
	virtual void Paint(HDC PaintDC,PAINTSTRUCT _FAR & PaintInfo);
	virtual void GetWindowClass(WNDCLASS& AWndClass);
    virtual LPSTR GetClassName();
    virtual void CloseWindow();
	virtual void SetupWindow();
	virtual struct Location GetNextCell(unsigned int x,unsigned int y,unsigned int direction);
    void Bloodspots(int x,int y,int exclude,int depth);
	virtual void NewBoard();
	virtual void Lose();
	virtual int Legal(int direction);
    virtual HBITMAP GetCorrectBitmap(int direction);
    virtual void CMNew(RTMessage Msg)= [CM_FIRST + 201];
	virtual void Up(RTMessage Msg) =   [CM_FIRST + 101];
	virtual void Right(RTMessage Msg) =[CM_FIRST + 102];
	virtual void Down(RTMessage Msg) = [CM_FIRST + 103];
	virtual void Left(RTMessage Msg) = [CM_FIRST + 104];
	};

void TMyApp::InitMainWindow()
	{
	MainWindow = new TMyWindow(NULL,Name);
	}

void TMyApp::InitInstance()
	{
    //Load the accelerator table...
	TApplication::InitInstance();
	HAccTable=LoadAccelerators(hInstance,"ACCELERATOR");
	}


TMyWindow::TMyWindow(PTWindowsObject AParent, LPSTR ATitle)
	: TWindow(AParent,ATitle)
     {
	 Attr.W=CSIZE*CELLSX+2;
	 Attr.H=CSIZE*CELLSY+42;
	 Attr.Style &=~(WS_MAXIMIZEBOX);
	 Attr.Style &=~(WS_THICKFRAME);
	 AssignMenu("MENU_1");

     Gray=LoadBitmap(GetApplication()->hInstance,"GRAY");
	 Cell  		 = LoadBitmap(GetApplication()->hInstance,"CELL");
	 LeftHanded  = LoadBitmap(GetApplication()->hInstance,"LEFTHANDED");
	 RightHanded = LoadBitmap(GetApplication()->hInstance,"RIGHTHANDED");
	 NtoE 		 = LoadBitmap(GetApplication()->hInstance,"NORTHTOEAST");
	 NtoW 		 = LoadBitmap(GetApplication()->hInstance,"NORTHTOWEST");
	 StoE 		 = LoadBitmap(GetApplication()->hInstance,"SOUTHTOEAST");
	 StoW 		 = LoadBitmap(GetApplication()->hInstance,"SOUTHTOWEST");
	 Hero 		 = LoadBitmap(GetApplication()->hInstance,"HERO");
	 Wumpus		 = LoadBitmap(GetApplication()->hInstance,"WUMPUS");
	 Bloodspot   = LoadBitmap(GetApplication()->hInstance,"BLOOD");
	 SlimePit	 = LoadBitmap(GetApplication()->hInstance,"SLIMEPIT");
	 GreenCell	 = LoadBitmap(GetApplication()->hInstance,"GREENCELL");
	 GreenBlood	 = LoadBitmap(GetApplication()->hInstance,"GREENBLOOD");

	 if(Bloodspot==NULL) MessageBox(0,"Loading failed","Uh-oh",MB_OK);

	 Status = ZERO;
	 }

void TMyWindow::SetupWindow()
	{
    unsigned int i,j,k,l;

	TWindow::SetupWindow();
	randomize();
	}

void TMyWindow::CMNew(RTMessage Msg)
	{
	HDC aDC;
	PAINTSTRUCT paint;

	NewBoard();
	aDC=GetDC(HWindow);
    Paint(aDC,paint);
    ReleaseDC(HWindow,aDC);
	}

void TMyWindow::NewBoard()
	{
	unsigned int i,j,k,l;
	struct Location temp;
    LPSTR err;

    Status |= GAMEINPROGRESS;
	//Randomly Assign Board elements...
	for(i=0;i<CELLSX;i++)
		for(j=0;j<CELLSY;j++)
			{
			Board[i][j].Attr = ZERO;
			k=random(100);
		    if(k<20)
				 {
				 Board[i][j].Bitmap=RightHanded;
				 Board[i][j].Attr |= ISRIGHTHANDED;
				 }    
			else if(k<40)
				{
				Board[i][j].Bitmap=LeftHanded;
				}
			else
				{
				Board[i][j].Bitmap=Cell;
				Board[i][j].Attr |= ISCELL;
				}
			}
	//Place our Hero close to the center of the board...
	Here.X=CELLSX/2; Here.Y=CELLSY/2;
	l=Here.X;
	Board[Here.X][Here.Y].Bitmap=Cell;
    Board[Here.X][Here.Y].Attr = ZERO;
	Board[Here.X][Here.Y].Attr = (ISCELL|ISVISIBLE);


	// Put the wumpus in a random location...
    i=random(CELLSX);
	j=random(CELLSY);
	Board[i][j].Bitmap=Wumpus;
    Board[i][j].Attr = ZERO;
	Board[i][j].Attr |= (ISWUMPUS | ISCELL);

	//Assign Bloodspots...
	Bloodspots(i,j,0,NUMSPOTS);

// Place slimepits
	for(k=0;k<SLIMEPITS;k++)
    	{
		i=random(CELLSX);
		j=random(CELLSY);
		while((Board[i][j].Attr & (ISBLOODSPOT | ISWUMPUS)!=0))
			{
 			i=random(CELLSX);
			j=random(CELLSY);
		 	}
		Board[i][j].Bitmap=SlimePit;
		Board[i][j].Attr = ZERO;
		Board[i][j].Attr |= (ISCELL | ISSLIMEPIT);

        //Place warning spots around current slimepit
		temp=GetNextCell(i,j,FROMNORTH);
		if(Board[temp.X][temp.Y].Attr & ISBLOODSPOT)
			Board[temp.X][temp.Y].Bitmap=GreenBlood;
        else
			Board[temp.X][temp.Y].Bitmap=GreenCell;
		Board[temp.X][temp.Y].Attr |= ISGREEN;

		temp=GetNextCell(i,j,FROMSOUTH);
		if(Board[temp.X][temp.Y].Attr & ISBLOODSPOT)
			Board[temp.X][temp.Y].Bitmap=GreenBlood;
        else
			Board[temp.X][temp.Y].Bitmap=GreenCell;
		Board[temp.X][temp.Y].Attr |= ISGREEN;

		temp=GetNextCell(i,j,FROMEAST);
		if(Board[temp.X][temp.Y].Attr & ISBLOODSPOT)
			Board[temp.X][temp.Y].Bitmap=GreenBlood;
        else
 			Board[temp.X][temp.Y].Bitmap=GreenCell;
		Board[temp.X][temp.Y].Attr |= ISGREEN;

		temp=GetNextCell(i,j,FROMWEST);
		if(Board[temp.X][temp.Y].Attr & ISBLOODSPOT)
			Board[temp.X][temp.Y].Bitmap=GreenBlood;
        else
			Board[temp.X][temp.Y].Bitmap=GreenCell;
		Board[temp.X][temp.Y].Attr |= ISGREEN;
		}

	}

void TMyWindow::Lose()
	{
    int i,j;
	Status = ZERO;
	for(i=0;i<CELLSX;i++)
		for(j=0;j<CELLSY;j++)
        	Board[i][j].Attr=ZERO;
	MessageBeep(MB_ICONEXCLAMATION);
    MessageBox(HWindow,"You Lose!","Oops",MB_OK+MB_ICONEXCLAMATION);
	}

void TMyWindow::Bloodspots(int x,int y,int exclude,int depth)
	{
	struct Location temp;

	if(depth>0)
   	 	{
		if(exclude != FROMNORTH)
			{
			temp=GetNextCell(x,y,FROMNORTH);
			if((Board[temp.X][temp.Y].Attr & ISWUMPUS)==0)
            	{
				Board[temp.X][temp.Y].Attr |=ISBLOODSPOT;
				Board[temp.X][temp.Y].Bitmap=Bloodspot;
				Bloodspots(temp.X,temp.Y,temp.From,depth-1);
                }
			}
		if(exclude !=FROMSOUTH)
			{
			temp=GetNextCell(x,y,FROMSOUTH);
			if((Board[temp.X][temp.Y].Attr & ISWUMPUS)==0)
            	{
				Board[temp.X][temp.Y].Attr |=ISBLOODSPOT;
				Board[temp.X][temp.Y].Bitmap=Bloodspot;
				Bloodspots(temp.X,temp.Y,temp.From,depth-1);
                }
			}
		if(exclude !=FROMEAST)
			{
			temp=GetNextCell(x,y,FROMEAST);
			if((Board[temp.X][temp.Y].Attr & ISWUMPUS)==0)
            	{
				Board[temp.X][temp.Y].Attr |=ISBLOODSPOT;
				Board[temp.X][temp.Y].Bitmap=Bloodspot;
				Bloodspots(temp.X,temp.Y,temp.From,depth-1);
                }
			}
		if(exclude !=FROMWEST)
			{
			temp=GetNextCell(x,y,FROMWEST);
			if((Board[temp.X][temp.Y].Attr & ISWUMPUS)==0)
            	{
				Board[temp.X][temp.Y].Attr |=ISBLOODSPOT;
				Board[temp.X][temp.Y].Bitmap=Bloodspot;
				Bloodspots(temp.X,temp.Y,temp.From,depth-1);
                }
			}
    	} 
	}

struct Location TMyWindow::GetNextCell(unsigned int x,unsigned int y,unsigned int direction)
	{
	// x and y are the coordinates of a cell.  This procedure finds the
	// next cell along the path out of the cell in direction. The from field
	//will indicate from which direction the cell was entered.  

	int i,j,k,t;
    struct Location temp;

    i=x; j=y; 
	switch(direction)
		{
		case(FROMNORTH):{j--;if(j<0) j=CELLSY-1;k=FROMSOUTH;}break;
		case(FROMSOUTH):{j++;if(j>=CELLSY) j=0;k=FROMNORTH;}break;
		case(FROMEAST): {i++;if(i>=CELLSX) i=0;k=FROMWEST;}break;
		case(FROMWEST): {i--;if(i<0) i=CELLSX-1;k=FROMEAST;}break;
		}
	while((Board[i][j].Attr & ISCELL)==0)//while not a cell
		{
		if((Board[i][j].Attr & ISRIGHTHANDED)!=0)//if a righthanded tunnel
			{
			switch(k)
				{
				case(FROMNORTH):{i--;if(i<0) i=CELLSX-1;k=FROMEAST;}break;
				case(FROMSOUTH):{i++;if(i>=CELLSX) i=0;k=FROMWEST;}break;
				case(FROMEAST): {j++;if(j>=CELLSY) j=0;k=FROMNORTH;}break;
				case(FROMWEST): {j--;if(j<0) j=CELLSY-1;k=FROMSOUTH;}break;
				}
			 }
		 else  //lefthanded tunnel 
			{
		    switch(k)
				{
				case(FROMNORTH):{i++;if(i>=CELLSX) i=0;k=FROMWEST;}break;
				case(FROMSOUTH):{i--;if(i<0) i=CELLSX-1;k=FROMEAST;}break;
				case(FROMEAST): {j--;if(j<0) j=CELLSY-1;k=FROMSOUTH;}break;
				case(FROMWEST): {j++;if(j>=CELLSY) j=0;k=FROMNORTH;}break;
				}
			 }
		}
	temp.X=i;
	temp.Y=j;
	temp.From=k;
    return temp;
    }

void TMyWindow::Paint(HDC PaintDC,PAINTSTRUCT _FAR & PaintInfo)
	{
	HDC MemDC;
	unsigned int i,j;

	MemDC=CreateCompatibleDC(PaintDC);
	for(i=0;i<CELLSX;i++)
		for(j=0;j<CELLSY;j++)
			{
			if(Board[i][j].Attr & ISVISIBLE) SelectObject(MemDC,Board[i][j].Bitmap);
            else SelectObject(MemDC,Gray);
				
			BitBlt(PaintDC,i*CSIZE,j*CSIZE,CSIZE,CSIZE,MemDC,0,0,SRCCOPY);
			}

	if(Status)
    	{
		SelectObject(MemDC,Hero);
		BitBlt(PaintDC,Here.X*CSIZE,Here.Y*CSIZE,CSIZE,CSIZE,MemDC,0,0,SRCAND);
        }

	DeleteDC(MemDC);
	}


LPSTR TMyWindow::GetClassName()
	{
    return"Wumpus";
    }

void TMyWindow::GetWindowClass(WNDCLASS& AWndClass)
	{
	TWindow::GetWindowClass(AWndClass);
	AWndClass.style |= CS_BYTEALIGNCLIENT;
	AWndClass.hbrBackground=CreateSolidBrush(RGB(192,192,192));
	}

void TMyWindow::CloseWindow()
	{
	DeleteObject(Cell);
	DeleteObject(LeftHanded);
	DeleteObject(RightHanded);
	DeleteObject(NtoE);
	DeleteObject(NtoW);
	DeleteObject(StoE);
	DeleteObject(StoW);
	DeleteObject(Hero);
	DeleteObject(Wumpus);
	DeleteObject(Bloodspot);
	DeleteObject(Gray);
	DeleteObject(SlimePit);
	DeleteObject(GreenBlood);
    DeleteObject(GreenCell);
	TWindow::CloseWindow();
	}

int TMyWindow::Legal(int Direction)
	{
	//Determines if it is legal to move in Direction.
	if(Board[Here.X][Here.Y].Attr & ISCELL)
		{
        return 1;//legal to move any direction out of a cell.
		}
	else
    {
	switch(Direction)   //Which direction do you want to go?
		{
		case(FROMNORTH):
			{
			if(Here.From==FROMNORTH) return 1;//Go back the way you came...
			else if(Here.From==FROMSOUTH) return 0;//Can't go straight through...
			else if(Board[Here.X][Here.Y].Attr & ISRIGHTHANDED)
				{
                if(Here.From==FROMWEST) return 1; else return 0;
				}
			else//lefthanded cell
				{
				if(Here.From==FROMEAST) return 1; else return 0;
				}
			}break;
		case(FROMSOUTH):
			{
			if(Here.From==FROMSOUTH) return 1;
			else if(Here.From==FROMNORTH) return 0;
			else if(Board[Here.X][Here.Y].Attr & ISRIGHTHANDED)
				{
				if(Here.From==FROMEAST) return 1; else return 0;
				}
			else
				{
				if(Here.From==FROMWEST) return 1; else return 0;
				}
			}break;
		case(FROMEAST):
			{
			if(Here.From==FROMEAST) return 1;
			else if(Here.From==FROMWEST) return 0;
			else if(Board[Here.X][Here.Y].Attr & ISRIGHTHANDED)
				{
				if(Here.From==FROMSOUTH) return 1; else return 0;
				}
			else
				{
				if(Here.From==FROMNORTH) return 1; else return 0;
				}
			}break;
		case(FROMWEST):
			{
			if(Here.From==FROMWEST) return 1;
			else if(Here.From==FROMEAST) return 0;
			else if(Board[Here.X][Here.Y].Attr & ISRIGHTHANDED)
				{
				if(Here.From==FROMNORTH) return 1; else return 0;
				}
			else
				{
				if(Here.From==FROMSOUTH) return 1; else return 0;
				}
			}break;
		}
	}

    }

HBITMAP TMyWindow::GetCorrectBitmap(int Direction)
	//Displays the correct bitmap for tunnels.  Direction carries the direction
	//from which our hero is entering the cell.
	{
	HBITMAP Temp;
	switch(Direction)//from which way are you coming?...
		{
		case(FROMNORTH):
			{
			if(Board[Here.X][Here.Y].Attr & ISRIGHTHANDED)//Righthanded cell.
				{
				if(Board[Here.X][Here.Y].Attr & (FROMSOUTH | FROMEAST))
					return RightHanded;//Draw whole thing
                else return NtoW;//Just draw one leg
				}
			else
				{
				if(Board[Here.X][Here.Y].Attr & (FROMSOUTH | FROMWEST))
					return LeftHanded;
                else return NtoE;
				}
			}break;
		case(FROMSOUTH):
			{
			if(Board[Here.X][Here.Y].Attr & ISRIGHTHANDED)
				{
				if(Board[Here.X][Here.Y].Attr & (FROMNORTH | FROMWEST))
					return RightHanded;
                else return StoE;
				}
			else
				{
				if(Board[Here.X][Here.Y].Attr & (FROMNORTH | FROMEAST))
					return LeftHanded;
                else return StoW;
				}
			}break;
		case(FROMEAST):
			{
			if(Board[Here.X][Here.Y].Attr & ISRIGHTHANDED)
				{
				if(Board[Here.X][Here.Y].Attr & (FROMNORTH | FROMWEST))
					return RightHanded;
                else return StoE;
				}
			else
				{
				if(Board[Here.X][Here.Y].Attr & (FROMSOUTH | FROMWEST))
					return LeftHanded;
                else return NtoE;
				}
			}break;
		case(FROMWEST):
			{
			if(Board[Here.X][Here.Y].Attr & ISRIGHTHANDED)
				{
				if(Board[Here.X][Here.Y].Attr & (FROMSOUTH | FROMEAST))
					return RightHanded;
                else return NtoW;
				}
			else
				{
				if(Board[Here.X][Here.Y].Attr & (FROMNORTH | FROMEAST))
					return LeftHanded;
                else return StoW;
				}
			}break;
		}
    }

void TMyWindow::Up(RTMessage Msg)
	{
	HDC DrawDC,MemDC;
		if(Legal(FROMNORTH))
        	{
			DrawDC=GetDC(HWindow);
			MemDC=CreateCompatibleDC(DrawDC);
			if(Status & INVISIBLE)
				SelectObject(MemDC,Gray);
            else
				SelectObject(MemDC,Board[Here.X][Here.Y].Bitmap);
			BitBlt(DrawDC,Here.X*CSIZE,Here.Y*CSIZE,CSIZE,CSIZE,MemDC,0,0,SRCCOPY);

			if(Status & TELEPORT)
				Here=GetNextCell(Here.X,Here.Y,Here.From);
			else if(--Here.Y<0)
				Here.Y=CELLSY-1;

			if((Board[Here.X][Here.Y].Attr & ISCELL)==0)
            	Board[Here.X][Here.Y].Bitmap=GetCorrectBitmap(FROMSOUTH);
			SelectObject(MemDC,Board[Here.X][Here.Y].Bitmap);
			BitBlt(DrawDC,Here.X*CSIZE,Here.Y*CSIZE,CSIZE,CSIZE,MemDC,0,0,SRCCOPY);
			SelectObject(MemDC,Hero);
			BitBlt(DrawDC,Here.X*CSIZE,Here.Y*CSIZE,CSIZE,CSIZE,MemDC,0,0,SRCAND);
			Here.From=FROMSOUTH;

			Board[Here.X][Here.Y].Attr |= (ISVISIBLE | FROMSOUTH);

 			ReleaseDC(HWindow,DrawDC);
			DeleteDC(MemDC);
			}
	}


void TMyWindow::Down(RTMessage Msg)
	{
	HDC DrawDC,MemDC;

		if(Legal(FROMSOUTH))
        	{
			DrawDC=GetDC(HWindow);
			MemDC=CreateCompatibleDC(DrawDC);
			if(Status & INVISIBLE)
				SelectObject(MemDC,Gray);
            else
				SelectObject(MemDC,Board[Here.X][Here.Y].Bitmap);
			BitBlt(DrawDC,Here.X*CSIZE,Here.Y*CSIZE,CSIZE,CSIZE,MemDC,0,0,SRCCOPY);
			if(Status & TELEPORT)
				Here=GetNextCell(Here.X,Here.Y,Here.From);
			else if(++Here.Y>=CELLSY)
				Here.Y=0;

			if((Board[Here.X][Here.Y].Attr & ISCELL)==0)
            	Board[Here.X][Here.Y].Bitmap=GetCorrectBitmap(FROMNORTH);
			SelectObject(MemDC,Board[Here.X][Here.Y].Bitmap);
			BitBlt(DrawDC,Here.X*CSIZE,Here.Y*CSIZE,CSIZE,CSIZE,MemDC,0,0,SRCCOPY);
			SelectObject(MemDC,Hero);
			BitBlt(DrawDC,Here.X*CSIZE,Here.Y*CSIZE,CSIZE,CSIZE,MemDC,0,0,SRCAND);

			Board[Here.X][Here.Y].Attr |=(ISVISIBLE | FROMNORTH);
			Here.From=FROMNORTH;

			ReleaseDC(HWindow,DrawDC);
			DeleteDC(MemDC);
			}
	}

void TMyWindow::Left(RTMessage Msg)
	{
	HDC DrawDC,MemDC;

		if(Legal(FROMWEST))
        	{
			DrawDC=GetDC(HWindow);
			MemDC=CreateCompatibleDC(DrawDC);
			if(Status & INVISIBLE)
				SelectObject(MemDC,Gray);
            else
				SelectObject(MemDC,Board[Here.X][Here.Y].Bitmap);
			BitBlt(DrawDC,Here.X*CSIZE,Here.Y*CSIZE,CSIZE,CSIZE,MemDC,0,0,SRCCOPY);
			if(Status & TELEPORT)
				Here=GetNextCell(Here.X,Here.Y,Here.From);
			else if(--Here.X<0)
				Here.X=CELLSX-1;

			if((Board[Here.X][Here.Y].Attr & ISCELL)==0)
            	Board[Here.X][Here.Y].Bitmap=GetCorrectBitmap(FROMEAST);
			SelectObject(MemDC,Board[Here.X][Here.Y].Bitmap);
			BitBlt(DrawDC,Here.X*CSIZE,Here.Y*CSIZE,CSIZE,CSIZE,MemDC,0,0,SRCCOPY);
   			SelectObject(MemDC,Hero);
			BitBlt(DrawDC,Here.X*CSIZE,Here.Y*CSIZE,CSIZE,CSIZE,MemDC,0,0,SRCAND);
			Here.From=FROMEAST;
			Board[Here.X][Here.Y].Attr |=(ISVISIBLE | FROMEAST);

			ReleaseDC(HWindow,DrawDC);
			DeleteDC(MemDC);
            }
	}

void TMyWindow::Right(RTMessage Msg)
	{
	HDC DrawDC,MemDC;

		if(Legal(FROMEAST))
        	{
			DrawDC=GetDC(HWindow);
			MemDC=CreateCompatibleDC(DrawDC);
			if(Status & INVISIBLE)
				SelectObject(MemDC,Gray);
            else
				SelectObject(MemDC,Board[Here.X][Here.Y].Bitmap);
			BitBlt(DrawDC,Here.X*CSIZE,Here.Y*CSIZE,CSIZE,CSIZE,MemDC,0,0,SRCCOPY);
			if(Status & TELEPORT)
				Here=GetNextCell(Here.X,Here.Y,Here.From);
			else if(++Here.X >=CELLSX)
				Here.X=0;

			if((Board[Here.X][Here.Y].Attr & ISCELL)==0)
            	Board[Here.X][Here.Y].Bitmap=GetCorrectBitmap(FROMWEST);
			SelectObject(MemDC,Board[Here.X][Here.Y].Bitmap);
			BitBlt(DrawDC,Here.X*CSIZE,Here.Y*CSIZE,CSIZE,CSIZE,MemDC,0,0,SRCCOPY);
   			SelectObject(MemDC,Hero);
			BitBlt(DrawDC,Here.X*CSIZE,Here.Y*CSIZE,CSIZE,CSIZE,MemDC,0,0,SRCAND);
			Here.From=FROMWEST;
			Board[Here.X][Here.Y].Attr |= (ISVISIBLE | FROMWEST);

			ReleaseDC(HWindow,DrawDC);
			DeleteDC(MemDC);
            }
	}




int PASCAL WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
	 LPSTR lpCmdLine, int nCmdShow)
       {
	   TMyApp MyApp("Hunt The Wumpus!",hInstance,hPrevInstance,lpCmdLine,nCmdShow);
	   MyApp.Run();
       return MyApp.Status;
       }


