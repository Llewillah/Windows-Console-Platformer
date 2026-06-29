
#include <iostream>
#include <Windows.h>
#include <list>
#include <string>
#include <chrono>

int nScreenWidth = 120;
int nScreenHeight = 30;
int curX = 0;

std::wstring map;

enum collectType
{
	coin, life, pUp
};

struct playerStats 
{
	int lives, curLevel;
};

playerStats ps;


struct vec2
{
	float x, y;

	vec2() : x(0), y(0) {}
	vec2(float x) : x(x), y(x) {}
	vec2(float x, float y) : x(x), y(y) {}
};

struct boxBounds
{
	float x1, x2, y1, y2;
	boxBounds() : x1(0), x2(0), y1(0), y2(0) {}
	boxBounds(float x1, float x2, float y1, float y2) : x1(x1), x2(x2), y1(y1), y2(y2) {}

	bool CheckCollision(boxBounds* check)
	{
		if (x1 <= check->x2 && x2 >= check->x1 && y1 < check->y2 && y2 > check->y1)
		{
			return true;
		}

		return false;
	}

	void ChangeSize(vec2 change) 
	{
		x2 += change.x;
		y2 += change.y;
	}
};

class shape
{

public:
	vec2 pos;
	shape() : pos(vec2()) {}
	shape(vec2 pos) : pos(pos) {}

	virtual void DisplayShape(wchar_t* screen) {}

	virtual void MoveShape(vec2 move) {}

	virtual void ChangeSize(vec2 newSize) {}
};

class rect : public shape
{

	char DISPLAY_CHAR = '#';
public:
	vec2 size;
	rect() : shape(vec2()), size(vec2()) {}
	rect(vec2 pos, vec2 size) : shape(pos), size(size) {}

	void DisplayShape(wchar_t* screen) override {
		for (int y = (int)pos.y; y < (int)pos.y + size.y; y++)
		{
			for (int x = (int)pos.x; x < (int)pos.x + size.x; x++)
			{
				if (x + nScreenWidth * y >= 0 && x + nScreenWidth * y < nScreenWidth * nScreenHeight - 1) { //makes sure all parts of sprite are on screen to prevent exception
					screen[(x-curX) + nScreenWidth * y] = DISPLAY_CHAR;
				}
			}
		}
	}

	void ChangeSize(vec2 newSize) override 
	{
		size = newSize;
	}
};

struct circle : shape
{
	int radius;

	circle() : shape(vec2()), radius(1) {}
	circle(vec2 pos, int radius) : shape(pos), radius(radius) {}

	void DisplayShape(wchar_t* screen) override {

	}

	void MoveShape(vec2 move) override {

	}
};

class object {
public:

	std::string name;
	shape* sprite;
	boxBounds col;
	vec2 pos;
	bool toDelete = false;

	object(std::string name, vec2 pos) : name(name), pos(pos) {}
	object(std::string name, vec2 pos, shape sprite) : name(name), pos(pos), sprite(&sprite) {}
	object(std::string name, vec2 pos, shape* sprite, boxBounds col) : name(name), pos(pos), sprite(sprite), col(col) {}

	void DisplayObj(wchar_t* screen)
	{
		sprite->DisplayShape(screen);
	}

	bool CheckCollision(boxBounds* check)
	{
		return col.CheckCollision(check);
	}

	void MoveObj(vec2 move) {

		pos.x += move.x;
		col.x1 += move.x;
		col.x2 += move.x;
		sprite->pos.x += move.x;

		pos.y += move.y;
		col.y1 += move.y;
		col.y2 += move.y;
		sprite->pos.y += move.y;

	}

	void SetObj(vec2 move) 
	{
		float changeX = col.x2 - col.x1;
		float changeY = col.y2 - col.y1;


		pos.x = move.x;
		col.x1 = move.x;
		col.x2 = move.x + changeX;
		sprite->pos.x = move.x;

		pos.y = move.y;
		col.y1 = move.y;
		col.y2 = move.y + changeY;
		sprite->pos.y = move.y;
	}

	virtual void OnCollision(object* collision, float dt) {}

	virtual void Update(float dt) {}
};

struct gameState 
{
	std::vector<object*> objects = std::vector<object*>();

	int CELL_SIZE = 3;

	std::string map[8] = { //0 - empty //1 - platform //2 - player //3 - enemy //4 powerUp
	"000000000000000000000000000000000000000000000000000000000000000003030000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
	"000000000000000030000000000000000000000000000000000000000000000000000000000000000000000000000000000400000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000",
	"000002000000000000000000000000000000000000000000000000000000000011111100000111110000000000000000000100000000000011111000000011111000000000000000000000000000000000000000000000000000000000000000111100000000",
	"000000000000000004000000000000000000000000000000000000000000040000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000001111100000000",
	"000000000000000011110000000000000000100000000100000000000000011000000000000000010000001110000000100100100001000000000000000000111000000010000010000000000000100000100000000000000001111000000011111100000000",
	"000000000000000000000000000000100300100030000100000000000000000000000000000000000030030000000000000000000003003000000000303000003030000110000011000000000001100000110000000010000000000000000111111100000000",
	"000000000000000000000300100000100000100000000100000000000000000000000000000000000000000000000000000000000000000000000000000000000000001110000011100000000011100000111000000010000000300300001111111100000000",
	"111111111111111111111111111111111111111111111111111000011111111111110000111111111111111111111111111111111111111111111111111111111111111111111111111111111111100000111111111111111111111111111111111111111111"
	};
};

class game;

class player : public object {
public: 
	bool grounded = false, frameCollision = false, powerUp = false;
	float jumpForce = 0, iFrame = 0;
	int sizeCheck = 2;

	player(vec2 pos, vec2 size) : object("player", pos, new rect(pos, size), boxBounds(pos.x, pos.x + size.x - 0.1, pos.y, pos.y + size.y)) {}

	void OnCollision(object* collision, float dt) override 
	{
		if (collision->name == "platform") 
		{
			if (pos.y + sizeCheck < collision->pos.y) {
				grounded = true;
				frameCollision = true;
				jumpForce = 0;
			}
			else if (pos.y - 1 > collision->pos.y)
			{
				jumpForce = 10;
			}
			else if (pos.x - collision->pos.x < 0) 
			{
				MoveObj(vec2(-50 * dt,0));
			} 
			else if (pos.x - collision->pos.x > 0)
			{
				MoveObj(vec2(50 * dt,0));
			}
		}
		else if (collision->name == "enemy") 
		{
			if (iFrame <= 0) {
				if (pos.y + sizeCheck < collision->pos.y) {
					collision->toDelete = true;
				}
				else
				{
					iFrame = 1;

					if (powerUp == true) 
					{
						powerUp = false;
						sprite->ChangeSize(vec2(3));
						col.ChangeSize(vec2(-1));
						sizeCheck = 2;
					}
					else 
					{
						toDelete = true;
					}
				}
				jumpForce = -30;
				grounded = false;
				MoveObj(vec2(0, jumpForce * 10 * dt));
			}
			
		}
		else if (collision->name == "collectable") 
		{
			if (!powerUp) 
			{
				collision->toDelete = true;
				powerUp = true;
				sprite->ChangeSize(vec2(4));
				col.ChangeSize(vec2(1));
				sizeCheck = 3;
				SetObj(vec2(pos.x, pos.y - 1));
			}
		}
	}

	void Update(float dt) override {
		if (GetAsyncKeyState((unsigned short)'A') & 0x8000)
		{
			MoveObj(vec2((-25 *dt), 0));
		}

		if (GetAsyncKeyState((unsigned short)'D') & 0x8000)
		{
			MoveObj(vec2(25 * dt,0));
			if (pos.x > curX + 30) 
			{
				curX++;
			}
		}

		if (GetAsyncKeyState((unsigned short)'R') & 0x8000)
		{
			toDelete = true;
		}

		if (GetAsyncKeyState(VK_SPACE) & 0x8000 && grounded)
		{
			jumpForce = -45;
			grounded = false;

			if (powerUp) {
				jumpForce -= 10;
			}
		}

		if (!frameCollision) 
		{
			grounded = false;
		}

		if (!grounded)
		{
			jumpForce += 100 * dt;
			MoveObj(vec2(0, jumpForce * dt));
		}
		frameCollision = false;

		if (iFrame > 0) 
		{
			iFrame -= dt;
		}

		if (pos.y > 35) 
		{
			toDelete = true;
		}
	}
};

class platform : public object 
{
public:
	platform(vec2 pos, vec2 size) : object("platform", pos, new rect(pos, size), boxBounds(pos.x, pos.x + size.x, pos.y, pos.y + size.y)) {}
};

class enemy : public object
{
	int moveForce = 15;
	float jumpForce = 0;
	bool grounded = false, colFrame = false;
public:
	enemy(vec2 pos, vec2 size) : object("enemy", pos, new rect(pos, size), boxBounds(pos.x, pos.x + size.x - 0.1, pos.y, pos.y + size.y)) {}

	void OnCollision(object* collision, float dt) override 
	{
		if (collision->name == "platform")
		{
			if (pos.y + 2 < collision->pos.y) {
				grounded = true;
				jumpForce = 0;
				colFrame = true;
			}
			else 
			{
				moveForce = -moveForce;
			}
		}
		else if (collision->name == "enemy")
		{
			moveForce = -moveForce;
		}
	}

	void Update(float dt) override 
	{
		MoveObj(vec2(moveForce * dt, 0));

		if (pos.y > 40) 
		{
			toDelete = true;
		}

		if (!colFrame) 
		{
			grounded = false;
		}

		if (!grounded) 
		{
			jumpForce += 100 * dt;
			MoveObj(vec2(0, jumpForce * dt));
		}

		colFrame = false;
	}
};

class collectable : public object 
{
public:
	collectType type;

	collectable(vec2 pos, collectType type) : object("collectable", pos, new rect(pos, vec2(3)), boxBounds(pos.x, pos.x + 3 - 0.1, pos.y, pos.y + 3)), type(type) {}
};


class game
{
	gameState gs;
	std::list<int> deleteObjects;
	bool reset = false;

public:
	game()
	{

	}

	void CheckUpdate(wchar_t* screen, float dt)
	{
		for (int i = 0; i < nScreenWidth * nScreenHeight - 1; i++)
		{
			screen[i] = ' ';
		}



		for (int i = 0 ; i < gs.objects.size(); i++)
		{
			for (object* obj2 : gs.objects)
			{
				if (gs.objects[i] != obj2 && gs.objects[i]->CheckCollision(&obj2->col))
				{
					gs.objects[i]->OnCollision(obj2, dt);
				}
			}

			gs.objects[i]->Update(dt);

			if (gs.objects[i]->pos.x < curX + nScreenWidth - 4 && gs.objects[i]->pos.x > curX) {
				gs.objects[i]->DisplayObj(screen);
			}

			if (gs.objects[i]->toDelete && gs.objects[i]->name != "player")
			{
				deleteObjects.push_back(i);
			}
			else if (gs.objects[i]->toDelete && gs.objects[i]->name == "player")
			{
				reset = true;
			}
		}

		while (deleteObjects.size() > 0) 
		{
			delete gs.objects[deleteObjects.back()];
			gs.objects.erase(gs.objects.begin() + deleteObjects.back());
			deleteObjects.pop_back();
		}

		if (reset == true) 
		{
			ResetGame();
			SetUpMap();
			reset = false;
			curX = 0;
		}
	}

	void SetUpMap()
	{
		for (int y = 0; y < 8; y++)
		{
			for (int x = 0; x < gs.map[y].length(); x++)
			{
				int check = (int)gs.map[y][x] - 48;
				SpawnObject(check, x, y);
			}
		}
	}

	void SpawnObject(int type, int x, int y) 
	{
		if (type == 1)
		{
			gs.objects.push_back(new platform(vec2(x * gs.CELL_SIZE, y * gs.CELL_SIZE), vec2(gs.CELL_SIZE, gs.CELL_SIZE)));
		}
		else if (type == 2)
		{
			gs.objects.push_back(new player(vec2(x * gs.CELL_SIZE, y * gs.CELL_SIZE), vec2(gs.CELL_SIZE, gs.CELL_SIZE)));
		}
		else if (type == 3)
		{
			gs.objects.push_back(new enemy(vec2(x * gs.CELL_SIZE, y * gs.CELL_SIZE), vec2(gs.CELL_SIZE, gs.CELL_SIZE)));
		}
		else if (type == 4) 
		{
			gs.objects.push_back(new collectable(vec2(x * gs.CELL_SIZE, y * gs.CELL_SIZE), pUp));
		}
	}
	

	void ResetGame() 
	{
		for (int i = 0; i < gs.objects.size(); i++) 
		{
			delete gs.objects[i];
		}
		gs.objects.clear();
	}

	void CheckState() 
	{
		
	}
};



int main()
{
	wchar_t* screen = new wchar_t[nScreenWidth * nScreenHeight];
	HANDLE hConsole = CreateConsoleScreenBuffer(GENERIC_READ | GENERIC_WRITE, 0, NULL, CONSOLE_TEXTMODE_BUFFER, NULL);
	SetConsoleActiveScreenBuffer(hConsole);
	DWORD dwBytesWritten = 0; // <----- something about windows, isnt useful but is needed to work

	auto tp1 = std::chrono::system_clock::now();
	auto tp2 = std::chrono::system_clock::now();

	game g = game();
	g.SetUpMap();
	//gameLoop
	while (1)
	{
		//Calculate delta time
		tp2 = std::chrono::system_clock::now();
		std::chrono::duration<float> elapsedTime = tp2 - tp1;
		tp1 = tp2;
		float dt = elapsedTime.count();

		
		g.CheckUpdate(screen, dt);

		screen[nScreenWidth * nScreenHeight - 1] = '\0';
		WriteConsoleOutputCharacter(hConsole, screen, nScreenWidth * nScreenHeight, { 0,0 }, &dwBytesWritten);
	}

	return 0;
}