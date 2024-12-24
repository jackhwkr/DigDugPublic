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

RECT gameWindow = { 8, 32, 199, 223 };

enum goType {
	TYPE_NOONE = -1,
	TYPE_PLAYER,
	TYPE_DIRT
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
		int GetID() {
			return goId;
		}
	private:
		char layer;
		int state;
		int goId;
};

std::vector<std::vector<Dirt>> dirtGrid(12, std::vector<Dirt>(12));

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
}

void UpdateGrid() {
	for (int i = 0; i < 12; i++) {
		for (int j = 0; j < 12; j++) {
			Play::DrawObject(Play::GetGameObject(dirtGrid[j][i].GetID()));
		}
	}
}

void UpdateCoin();

enum gameObjectType {
	TYPE_NOONE = -1,
	TYPE_COIN,
};

// The entry point for a PlayBuffer program
void MainGameEntry(PLAY_IGNORE_COMMAND_LINE) {
	Play::CreateManager( DISPLAY_WIDTH, DISPLAY_HEIGHT, DISPLAY_SCALE );
	Play::CreateGameObject(TYPE_PLAYER, { DISPLAY_WIDTH / 2, DISPLAY_HEIGHT / 2 }, 8, "taizoWalkRightA");
	SetupGrid();
}

// Called by PlayBuffer every frame (60 times a second!)
bool MainGameUpdate(float elapsedTime) {
	if (taizo_GameState.updateTimer) taizo_GameState.timer += elapsedTime;
	Play::ClearDrawingBuffer( Play::cBlack );
	GetInputs();
	UpdateGrid();
	UpdateTaizo();
	DrawBorders();
	Play::PresentDrawingBuffer();
	return Play::KeyDown( VK_ESCAPE );
}

// Gets called once when the player quits the game 
int MainGameExit(void) {
	Play::DestroyManager();
	return PLAY_OK;
}

