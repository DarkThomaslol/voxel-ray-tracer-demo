#include "scene/scene_loader.h"

namespace Tmpl8
{
	void ProceduralSceneLoader::Load(Scene& scene)
	{
		// initialize the scene using Perlin noise, parallel over z
		for (int z = 0; z < 128; z++)
		{
			const float fz = (float)z / WORLDSIZE;
			for (int y = 0; y < WORLDSIZE; y++)
			{
				float fx = 0, fy = (float)y / WORLDSIZE;
				for (int x = 0; x < WORLDSIZE; x++, fx += 1.0f / WORLDSIZE)
				{
					const float n = noise3D(fx, fy, fz);
					scene.Set(x, y, z, (uint8_t)(n > 0.09f ? 0x020101 * y : 0));
				}
			}
		}
	}


	FileSceneLoader::FileSceneLoader(const std::string& path) : filePath(path)
	{ 
	}

	void FileSceneLoader::Load(Scene& scene)
	{
		gzFile f = gzopen(filePath.c_str(), "rb");
		int3 size;
		gzread(f, &size, sizeof(int3));

		uint* temp = new uint[size.x * size.y * size.z];
		gzread(f, temp, size.x * size.y * size.z * 4);
		gzclose(f);

		for (int z = 0; z < size.z; z++)
			for (int y = 0; y < size.y; y++)
				for (int x = 0; x < size.x; x++)
					scene.Set(x, y, z, (uint8_t)temp[x + y * size.x + z * size.x * size.y]);

		delete[] temp;
	}
}
