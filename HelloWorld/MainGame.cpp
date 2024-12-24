#define PLAY_IMPLEMENTATION
#define PLAY_USING_GAMEOBJECT_MANAGER
#include "Play.h"

int DISPLAY_WIDTH = 256;
int DISPLAY_HEIGHT = 224;
int DISPLAY_SCALE = 3;

struct GameState {
	float timer = 0;
	int spriteId = 0;
	bool updateTimer = false;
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
	void SetState(int _state) {
		state = _state;
	}
private:
	char layer;
	int state;
	int goId;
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

void UpdateTaizo() {
	GameObject& taizo = Play::GetGameObjectByType(TYPE_PLAYER);

	int walkState1 = -1;
	int walkState2 = -1;

	switch (input.priorityKey) {
		case 'W':
			walkState1 = Play::GetSpriteId("taizoWalkUpA");
			walkState2 = Play::GetSpriteId("taizoWalkUpB");
			taizo.velocity = { 0, -1 };
			break;
		case 'A':
			walkState1 = Play::GetSpriteId("taizoWalkLeftA");
			walkState2 = Play::GetSpriteId("taizoWalkLeftB");
			taizo.velocity = { -1, 0 };
			break;
		case 'S':
			walkState1 = Play::GetSpriteId("taizoWalkDownA");
			walkState2 = Play::GetSpriteId("taizoWalkDownB");
			taizo.velocity = { 0, 1 };
			break;
		case 'D':
			walkState1 = Play::GetSpriteId("taizoWalkRightA");
			walkState2 = Play::GetSpriteId("taizoWalkRightB");
			taizo.velocity = { 1, 0 };
			break;
	}

	//checks if any other movement key has been input
	if (walkState1 != -1 && walkState1 != NULL) taizo.spriteId = ((int)(taizo_GameState.timer * 100) % 2 == 1) ? walkState1 : walkState2;

	//allows timer to update if movement was made
	taizo_GameState.updateTimer = (walkState1 != -1);

	Play::UpdateGameObject(taizo);
	taizo.pos = (taizo.pos.x > 184 || taizo.pos.x < 8 || taizo.pos.y > 208 || taizo.pos.y < 32) ? taizo.oldPos : taizo.pos; //this is wrong? i dont think it is anymore but maybe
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

	//temp
	//dirtGrid[2][3].SetState(11);
	//dirtGrid[7][9].SetState(11);
	//dirtGrid[9][2].SetState(11);
}

void UpdateGrid() {
	for (int i = 0; i < 12; i++) {
		for (int j = 0; j < 12; j++) {
			Play::DrawObject(Play::GetGameObject(dirtGrid[j][i].GetID()));
			Play::DrawSprite("dirtOverlay_12", Play::GetGameObject(dirtGrid[j][i].GetID()).pos, dirtGrid[j][i].GetState());
		}
	}
}

void DrawWord(std::string str, std::string sprite, int xPos, int yPos) {
	std::reverse(str.begin(), str.end());
	for (int i = 0; i < str.length(); i++) {
		int frameNo = 0;
		switch (str[i]) {
			case '0':
				frameNo = 0;
				break;
			case '1':
				frameNo = 1;
				break;
			case '2':
				frameNo = 2;
				break;
			case '3':
				frameNo = 3;
				break;
			case '4':
				frameNo = 4;
				break;
			case '5':
				frameNo = 5;
				break;
			case '6':
				frameNo = 6;
				break;
			case '7':
				frameNo = 7;
				break;
			case '8':
				frameNo = 8;
				break;
			case '9':
				frameNo = 9;
				break;
			case 'a':
				frameNo = 10;
				break;
			case 'b':
				frameNo = 11;
				break;
			case 'c':
				frameNo = 12;
				break;
			case 'd':
				frameNo = 13;
				break;
			case 'e':
				frameNo = 14;
				break;
			case 'f':
				frameNo = 15;
				break;
			case 'g':
				frameNo = 16;
				break;
			case 'h':
				frameNo = 17;
				break;
			case 'i':
				frameNo = 18;
				break;
			case 'j':
				frameNo = 19;
				break;
			case 'k':
				frameNo = 20;
				break;
			case 'l':
				frameNo = 21;
				break;
			case 'm':
				frameNo = 22;
				break;
			case 'n':
				frameNo = 23;
				break;
			case 'o':
				frameNo = 24;
				break;
			case 'p':
				frameNo = 25;
				break;
			case 'q':
				frameNo = 26;
				break;
			case 'r':
				frameNo = 27;
				break;
			case 's':
				frameNo = 28;
				break;
			case 't':
				frameNo = 29;
				break;
			case 'u':
				frameNo = 30;
				break;
			case 'v':
				frameNo = 31;
				break;
			case 'w':
				frameNo = 32;
				break;
			case 'x':
				frameNo = 33;
				break;
			case 'y':
				frameNo = 34;
				break;
			case 'z':
				frameNo = 35;
				break;
			case '!':
				frameNo = 36;
				break;
			case '.':
				frameNo = 37;
				break;
			case '\'':
				frameNo = 38;
				break;
			case '©':
				frameNo = 39;
				break;
		}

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