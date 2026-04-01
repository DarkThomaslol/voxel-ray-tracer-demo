#pragma once
#include "scene.h"

namespace Tmpl8
{
	class SceneLoader
	{
	public:
		virtual ~SceneLoader() = default;
		virtual void Load(Scene& scene) = 0;
	};

	class ProceduralSceneLoader : public SceneLoader
	{
	public:
		void Load(Scene& scene) override;
	};

	class FileSceneLoader : public SceneLoader
	{
	public:
		FileSceneLoader(const std::string& path);
		void Load(Scene& scene) override;
	private:
		std::string filePath;
	};
}