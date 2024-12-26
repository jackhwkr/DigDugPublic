#define PLAY_IMPLEMENTATION
#define PLAY_USING_GAMEOBJECT_MANAGER
#include "Play.h"
#include <windows.h>

void LogMessage(const char* message) {
	OutputDebugStringA(message);
	OutputDebugStringA("\n");
}

int DISPLAY_WIDTH = 256;
int DISPLAY_HEIGHT = 224;
int DISPLAY_SCALE = 3;

struct GameState {
	float timer = 0;
	int spriteId = 0;
	bool updateTimer = false;
	int pos[2] = { 0, 0 };
	bool moving = false;
};

struct Input {
	bool w = false;
	bool a = false;
	bool s = false;
	bool d = false;

	//int priorityKey = 0;
	char priorityKey = 0;
};

GameState taizo_GameState;
Input input;
int score = 0;
int highScore = 10000;
int roundNo = 1;

RECT gameWindow = { 8, 32, 199, 223 };

enum goType {
	TYPE_NOONE = -1,
	TYPE_PLAYER,
	TYPE_DIRT,
	TYPE_SCORE,
	TYPE_ROCK
};

class Dirt {
public:
	Dirt() {
		layer = 'A';
		state = 0;
		goId = 0;
		//sides = { 0, 0, 0, 0 };
	}
	Dirt(char _layer, int _state, int _goId) {
		layer = _layer;
		state = _state;
		goId = _goId;
	}
	int GetState() {
		return state;
	}
	int GetID() {
		return goId;
	}
	int GetSide(int dir) {
		return sides[dir];
	}
	void SetState(int _state) {
		state = _state;

		//STATES
		// 0 = (0, 0, 0, 0)
		// 1 = (0, 0, 1, 0)
		// 2 = (1, 0, 0, 0)
		// 3 = (0, 1, 0, 0)
		// 4 = (0, 0, 0, 1)
		// 5 = (1, 0, 1, 0)
		// 6 = (0, 1, 0, 1)
		// 7 = (0, 1, 1, 0)
		// 8 = (0, 0, 1, 1)
		// 9 = (1, 1, 0, 0)
		//10 = (1, 0, 0, 1)
		//11 = else
	}
	void SetSide(int axis, bool pos) {
		if (pos) { //axis = 0 > 1, axis = 1 > 2
			sides[axis + 1] = 1;
			LogMessage(("| Moving along axis " + std::to_string(axis) + " towards pos, set side " + std::to_string(axis + 1) + " to 1.").c_str());
		}
		else { //axis = 0 > 3, axis = 1 > 0
			sides[((axis + 1) % 2) * 3] = 1;
			LogMessage(("| Moving along axis " + std::to_string(axis) + " towards neg, set side " + std::to_string(axis * 3) + " to 1.").c_str());
		}
		LogMessage(("| sides[0] == " + std::to_string(sides[0])).c_str());
		LogMessage(("| sides[1] == " + std::to_string(sides[1])).c_str());
		LogMessage(("| sides[2] == " + std::to_string(sides[2])).c_str());
		LogMessage(("| sides[3] == " + std::to_string(sides[3])).c_str());

		switch (sides[0] + sides[1] + sides[2] + sides[3]) {
			case 0:
				state = 0;
				break;
			case 1:
				state = (sides[2] == 1) ? 1 : (sides[0] == 1) ? 2 : (sides[1] == 1) ? 3 : 4;
				break;
			case 2:
				if (sides[0] == 1 && sides[2] == 1) state = 5;
				if (sides[1] == 1 && sides[3] == 1) state = 6;
				if (sides[1] == 1 && sides[2] == 1) state = 7;
				if (sides[2] == 1 && sides[3] == 1) state = 8;
				if (sides[0] == 1 && sides[1] == 1) state = 9;
				if (sides[0] == 1 && sides[3] == 1) state = 10;
				break;
			default:
				state = 11;
				break;
		}
		LogMessage(("| state == " + std::to_string(state)).c_str());
	}
private:
	char layer;
	int state;
	int goId;
	int sides[4] = { 0, 0, 0, 0 };
};

std::vector<std::vector<Dirt>> dirtGrid(12, std::vector<Dirt>(12));
std::vector<int> rocks;

void GetInputs() {
	input.w = Play::KeyDown('W');
	input.a = Play::KeyDown('A');
	input.s = Play::KeyDown('S');
	input.d = Play::KeyDown('D');

	//in case multiple keys are down, the priority key will be read as the only key down
	input.priorityKey = (input.w) ? 'W' : (input.s) ? 'S' : (input.d) ? 'D' : (input.a) ? 'A' : 0;
}

void DirtCollision(Point2D oldPos) {
	int oldCoords[2] = { (oldPos.x - 8) / 16, (oldPos.y - 32) / 16 };

	LogMessage(("Moving from (" + std::to_string(oldCoords[0]) + ", " + std::to_string(oldCoords[1]) + ") to (" + std::to_string(taizo_GameState.pos[0]) + ", " + std::to_string(taizo_GameState.pos[1]) + ")").c_str());

	int axis = (oldCoords[0] == taizo_GameState.pos[0]) ? 1 : 0;
	LogMessage(("axis = (" + std::to_string(oldCoords[0]) + " == " + std::to_string(taizo_GameState.pos[0]) + ") : " + std::to_string(axis)).c_str());

	bool pos = (oldCoords[axis] < taizo_GameState.pos[axis]);

	LogMessage(("dirtGrid[" + std::to_string(oldCoords[1]) + "][" + std::to_string(oldCoords[0]) + "].SetSide(" + std::to_string(axis) + ", " + std::to_string(pos) + ")").c_str());
	dirtGrid[oldCoords[1]][oldCoords[0]].SetSide(axis, pos);

	LogMessage(("dirtGrid[" + std::to_string(taizo_GameState.pos[1]) + "][" + std::to_string(taizo_GameState.pos[0]) + "].SetSide(" + std::to_string(axis) + ", " + std::to_string(!pos) + ")").c_str());
	dirtGrid[taizo_GameState.pos[1]][taizo_GameState.pos[0]].SetSide(axis, !pos);
}

void MoveTo(Point2D destination) {
	GameObject& taizo = Play::GetGameObjectByType(TYPE_PLAYER);;
	Point2D dist = destination - taizo.pos;
	taizo.pos.x += (dist.x > 0) ? 0.5 : (dist.x < 0) ? -0.5 : 0;
	taizo.pos.y += (dist.y > 0) ? 0.5 : (dist.y < 0) ? -0.5 : 0;

	taizo_GameState.moving = (taizo.pos != destination);
}

void UpdateTaizo() {
	GameObject& taizo = Play::GetGameObjectByType(TYPE_PLAYER);

	int walkState1 = -1;
	int walkState2 = -1;

	Point2D oldPos = taizo.pos;
	if (!taizo_GameState.moving) {
		taizo_GameState.moving = true;
		switch (input.priorityKey) {
			case 'W':
				walkState1 = Play::GetSpriteId("taizoWalkUpA");
				walkState2 = Play::GetSpriteId("taizoWalkUpB");
				//taizo.velocity = { 0, -1 };
				taizo_GameState.pos[1] -= 1;
				break;
			case 'A':
				walkState1 = Play::GetSpriteId("taizoWalkLeftA");
				walkState2 = Play::GetSpriteId("taizoWalkLeftB");
				//taizo.velocity = { -1, 0 };
				taizo_GameState.pos[0] -= 1;
				break;
			case 'S':
				walkState1 = Play::GetSpriteId("taizoWalkDownA");
				walkState2 = Play::GetSpriteId("taizoWalkDownB");
				//taizo.velocity = { 0, 1 };
				taizo_GameState.pos[1] += 1;
				break;
			case 'D':
				walkState1 = Play::GetSpriteId("taizoWalkRightA");
				walkState2 = Play::GetSpriteId("taizoWalkRightB");
				//taizo.velocity = { 1, 0 };
				taizo_GameState.pos[0] += 1;
				break;
			default:
				taizo_GameState.moving = false;
				break;
		}
		if (taizo_GameState.moving && taizo_GameState.pos[0] > -1 && taizo_GameState.pos[0] < 12 && taizo_GameState.pos[1] > -1 && taizo_GameState.pos[1] < 12) DirtCollision(oldPos);
	}

	

	//taizo.pos = Point2D(taizo_GameState.pos[0] * 16 + 8, taizo_GameState.pos[1] * 16 + 32);
	MoveTo(Point2D(taizo_GameState.pos[0] * 16 + 8, taizo_GameState.pos[1] * 16 + 32));
	//if (taizo_GameState.moving) DirtCollision(oldPos);
	//checks if any other movement key has been input
	if (walkState1 != -1 && walkState1 != NULL) taizo.spriteId = ((int)(taizo_GameState.timer * 100) % 2 == 1) ? walkState1 : walkState2;

	//allows timer to update if movement was made
	taizo_GameState.updateTimer = (walkState1 != -1);

	Play::UpdateGameObject(taizo);
	taizo.pos = (taizo.pos.x > 184 || taizo.pos.x < 8 || taizo.pos.y > 208 || taizo.pos.y < 32) ? oldPos : taizo.pos; //this is wrong? i dont think it is anymore but maybe
	//if (taizo.pos != oldPos) DirtCollision(oldPos);
	taizo_GameState.pos[0] += (taizo_GameState.pos[0] > 11) ? -1 : (taizo_GameState.pos[0] < 0) ? 1 : 0;
	taizo_GameState.pos[1] += (taizo_GameState.pos[1] > 11) ? -1 : (taizo_GameState.pos[1] < 0) ? 1 : 0;
	taizo.velocity = { 0, 0 };
	Play::DrawObject(taizo);
}

void DrawBorders() {
	//ALL FOR DEBUGGING, REMOVE IN FINAL PRODUCT

	bool outerRim = false;
	if (outerRim) {
		Play::DrawLine({ (int)gameWindow.left, (int)gameWindow.top }, { (int)gameWindow.left, (int)gameWindow.bottom }, Play::cRed);
		Play::DrawLine({ (int)gameWindow.left, (int)gameWindow.bottom }, { (int)gameWindow.right, (int)gameWindow.bottom }, Play::cRed);
		Play::DrawLine({ (int)gameWindow.right, (int)gameWindow.bottom }, { (int)gameWindow.right, (int)gameWindow.top }, Play::cRed);
		Play::DrawLine({ (int)gameWindow.right, (int)gameWindow.top }, { (int)gameWindow.left, (int)gameWindow.top }, Play::cRed);
	}

	bool gridLines = false;
	if (gridLines) {
		for (int i = 0; i < 12; i++) {
			Play::DrawLine({ 16 * i + 8, (int)gameWindow.top }, { 16 * i + 8, (int)gameWindow.bottom }, Play::cOrange);
			Play::DrawLine({ (int)gameWindow.left, 16 * i + 32 }, { (int)gameWindow.right, 16 * i + 32 }, Play::cOrange);
		}
	}
}

void SetupGrid() {
	for (int i = 0; i < 12; i++) {
		for (int j = 0; j < 12; j++) {
			if (i < 3) dirtGrid[i][j] = Dirt('A', 0, Play::CreateGameObject(TYPE_DIRT, { 16 * j + 8, 16 * i + 32 }, 8, "dirtA")); 
			else if (i < 6) dirtGrid[i][j] = Dirt('B', 0, Play::CreateGameObject(TYPE_DIRT, { 16 * j + 8, 16 * i + 32 }, 8, "dirtB"));
			else if (i < 9) dirtGrid[i][j] = Dirt('C', 0, Play::CreateGameObject(TYPE_DIRT, { 16 * j + 8, 16 * i + 32 }, 8, "dirtC"));
			else dirtGrid[i][j] = Dirt('D', 0, Play::CreateGameObject(TYPE_DIRT, { 16 * j + 8, 16 * i + 32 }, 8, "dirtD"));
		}
	}

	/*
	for (int i = 0; i < 5; i++) {
		dirtGrid[i][5].SetState(5);
	}
	dirtGrid[5][4].SetState(3);
	dirtGrid[5][5].SetState(11);
	dirtGrid[5][6].SetState(4);

	//left pooka
	dirtGrid[1][1].SetState(1);
	dirtGrid[2][1].SetState(5);
	dirtGrid[3][1].SetState(5);
	dirtGrid[4][1].SetState(2);

	//fygar
	dirtGrid[7][1].SetState(3);
	dirtGrid[7][2].SetState(6);
	dirtGrid[7][3].SetState(6);
	dirtGrid[7][4].SetState(4);

	//top right pooka
	dirtGrid[1][8].SetState(3);
	dirtGrid[1][9].SetState(6);
	dirtGrid[1][10].SetState(4);

	//bottom right pooka
	dirtGrid[6][8].SetState(1);
	dirtGrid[7][8].SetState(5);
	dirtGrid[8][8].SetState(5);
	dirtGrid[9][8].SetState(5);
	dirtGrid[10][8].SetState(2);
	*/
}

void UpdateGrid() {
	for (int i = 0; i < 12; i++) {
		for (int j = 0; j < 12; j++) {
			Play::DrawObject(Play::GetGameObject(dirtGrid[j][i].GetID()));
			Play::DrawSprite("dirtOverlay_12", Play::GetGameObject(dirtGrid[j][i].GetID()).pos, dirtGrid[j][i].GetState());
		}
	}
}

int ReadLetter(char ch) {
	switch (ch) {
		case '0':
			return 0;
		case '1':
			return 1;
		case '2':
			return 2;
		case '3':
			return 3;
		case '4':
			return 4;
		case '5':
			return 5;
		case '6':
			return 6;
		case '7':
			return 7;
		case '8':
			return 8;
		case '9':
			return 9;
		case 'a':
			return 10;
		case 'b':
			return 11;
		case 'c':
			return 12;
		case 'd':
			return 13;
		case 'e':
			return 14;
		case 'f':
			return 15;
		case 'g':
			return 16;
		case 'h':
			return 17;
		case 'i':
			return 18;
		case 'j':
			return 19;
		case 'k':
			return 20;
		case 'l':
			return 21;
		case 'm':
			return 22;
		case 'n':
			return 23;
		case 'o':
			return 24;
		case 'p':
			return 25;
		case 'q':
			return 26;
		case 'r':
			return 27;
		case 's':
			return 28;
		case 't':
			return 29;
		case 'u':
			return 30;
		case 'v':
			return 31;
		case 'w':
			return 32;
		case 'x':
			return 33;
		case 'y':
			return 34;
		case 'z':
			return 35;
		case '!':
			return 36;
		case '.':
			return 37;
		case '\'':
			return 38;
		case '©':
			return 39;
		default:
			return 0;
	}
}

void DrawWord(std::string str, std::string sprite, int xPos, int yPos) {
	std::reverse(str.begin(), str.end());
	for (int i = 0; i < str.length(); i++) {
		int frameNo = ReadLetter(str[i]);
		Play::DrawSprite(sprite.c_str(), {xPos - 8 * i, yPos}, frameNo);
	}
}

void DrawFlowers() {
	for (int i = 0; i < roundNo / 10; i++) {
		if (i > 11) break;
		int frameNo = ((roundNo / 10) % 2) + 1;
		if (i % 2 == 1) frameNo = (frameNo == 1) ? 2 : 1;
		Play::DrawSprite("ddFlower_3", { 184 - 16 * i, 9 }, frameNo);
	}
	for (int i = 0; i < roundNo % 10; i++) {
		if (i + roundNo / 10 > 11) break;
		Play::DrawSprite("ddFlower_3", { 184 - 16 * (i + roundNo / 10), 9 }, 0);
	}
}

void UpdateUI() {
	//HI-
	DrawWord("hi", "ddTextRed_40", 208, 16);
	Play::DrawLine({ 218, 19 }, { 222, 19 }, Play::cRed);

	//SCORE
	DrawWord("score", "ddTextRed_40", 240, 24);

	//high score number
	DrawWord(std::to_string(highScore), "ddTextWhite_40", 240, 32);

	//1UP
	DrawWord("1up", "ddTextRed_40", 216, 56);

	//player one score number
	DrawWord(std::to_string(score), "ddTextWhite_40", 240, 64);

	//ROUND
	DrawWord("round", "ddTextWhite_40", 232, 200);

	//round number
	DrawWord(std::to_string(roundNo), "ddTextWhite_40", 240, 208);

	//flowers
	DrawFlowers();
}

void SpawnRocks() {
	for (int i = 0; i < 3; i++) {
		rocks.push_back(Play::CreateGameObject(TYPE_ROCK, { -16, -16 }, 8, "rock_4"));
	}

	Play::GetGameObject(rocks[0]).pos = { 2 * 16 + 8, 3 * 16 + 32 };
	Play::GetGameObject(rocks[1]).pos = { 7 * 16 + 8, 9 * 16 + 32 };
	Play::GetGameObject(rocks[2]).pos = { 9 * 16 + 8, 2 * 16 + 32 };
}

void UpdateRocks() {
	for (int i : rocks) {
		Play::DrawObject(Play::GetGameObject(i));
	}
}

// The entry point for a PlayBuffer program
void MainGameEntry(PLAY_IGNORE_COMMAND_LINE) {
	Play::CreateManager(DISPLAY_WIDTH, DISPLAY_HEIGHT, DISPLAY_SCALE);
	Play::CreateGameObject(TYPE_PLAYER, { 88, 112 }, 8, "taizoWalkRightA");
	taizo_GameState.pos[0] = 5;
	taizo_GameState.pos[1] = 5;
	SetupGrid();
	SpawnRocks(); //shouldnt be in here, should be in start level function
}

// Called by PlayBuffer every frame (60 times a second!)
bool MainGameUpdate(float elapsedTime) {
	if (taizo_GameState.updateTimer) taizo_GameState.timer += elapsedTime;
	highScore = (score > highScore) ? score : highScore;
	Play::ClearDrawingBuffer(Play::cBlack);
	GetInputs();
	UpdateGrid();
	UpdateTaizo();
	DrawBorders();
	UpdateUI();
	UpdateRocks();
	roundNo += (Play::KeyPressed(VK_SPACE)) ? 1 : 0;
	Play::PresentDrawingBuffer();
	return Play::KeyDown(VK_ESCAPE);
}

// Gets called once when the player quits the game 
int MainGameExit(void) {
	Play::DestroyManager();
	return PLAY_OK;
}

//l1 rock locations 
// [2][3]
// [7][9]
// [9][2]

/*
*  0- 0
*  1- 1
*  2- 2
*  3- 3
*  4- 4
*  5- 5
*  6- 6
*  7- 7
*  8- 8
*  9- 9
* 10- a
* 11- b
* 12- c
* 13- d
* 14- e
* 15- f
* 16- g
* 17- h
* 18- i
* 19- j
* 20- k
* 21- l
* 22- m
* 23- n
* 24- o
* 25- p
* 26- q
* 27- r
* 28- s
* 29- t
* 30- u
* 31- v
* 32- w
* 33- x
* 34- y
* 35- z
* 36- !
* 37- .
* 38- '
* 39- ©
*/