#include "functions.h"
#include <iostream>
#include <fstream>

enum levelDataType {
	pooka,
	fygar,
	rock,
	hole
};

int ReadData(levelDataType dataType, std::string levelData, int pointer) {
	int count = levelData[pointer] * 16;
	count -= (count > 912) ? 880 : 768;
	pointer++;
	count += (levelData[pointer] > 57) ? levelData[pointer] - 55 : levelData[pointer] - 48;

	LogMessage(("count = " + std::to_string(count)).c_str());

	pointer += 2;

	for (int i = 0; i < count; i++) {
		LogMessage(("Pointer = " + std::to_string(pointer)).c_str());

		int y = levelData[pointer];
		int x = levelData[pointer + 1];
		y -= (y > 57) ? 55 : 48;
		x -= (x > 57) ? 55 : 48;

		switch (dataType) {
			case pooka:
			case fygar:
				//SpawnEnemy(dataType, y, x);
				break;
			case rock:
				//SpawnRock(y, x);
				break;
			case hole:
				int state = levelData[pointer + 2];
				state -= (state > 57) ? 55 : 48;
				//dirtGrid[y][x].SetSides(state);
				pointer++;
		}
		pointer += 3;
	}

	return pointer;
}

void LevelSetup() {
	//1. open levelData
	std::ifstream levelDataF("dd_levelData.txt");
	std::string levelData;
	for (int i = 0; i <= roundNo; i++) {
		std::getline(levelDataF, levelData);
	}
	int pointer = 0;

	LogMessage(("levelData > " + levelData).c_str());

	//2. setup/reset grid
	SetupGrid();

	//3. create pookas
	pointer = ReadData(pooka, levelData, pointer);

	//4. create fygars
	pointer = ReadData(fygar, levelData, pointer);

	//5. create rocks
	pointer = ReadData(rock, levelData, pointer);

	//6. create holes
	pointer = ReadData(hole, levelData, pointer);
}