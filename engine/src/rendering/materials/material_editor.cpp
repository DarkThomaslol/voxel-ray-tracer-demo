#include "rendering/materials/material_editor.h"
#include "rendering/materials/brdf/brdf_metal_ior.h"
#include "imgui.h"

namespace Tmpl8
{
	//Display names for existing materials
	static const char* kMatNames[] = {
		"No material",
        "Standard",
        "custom"  //For anything added at runtime
	};
	static constexpr int kNamedCount = (int)(sizeof(kMatNames) / sizeof(kMatNames[0]));

	MaterialEditor::MaterialEditor() :
		isInitialized(false),
		manager(nullptr),
		selectedIndex(0),
		bufferDirty(false)
	{
	}

	bool MaterialEditor::Initialize(MaterialManager* materialManager)
	{
		if (isInitialized) return true;

		manager = materialManager;
		if (!manager) return false;

		LoadBuffer(0);

		isInitialized = true;
		return true;
	}

    /* AI generated the code below */

	void MaterialEditor::LoadBuffer(uint index)
	{
		editBuffer = manager->GetMaterial(index);
		bufferDirty = false;
		selectedIndex = index;
	}

	void MaterialEditor::CommitBuffer(uint index)
	{
		manager->UpdateMaterial(index, editBuffer);
		bufferDirty = false;
	}

	bool MaterialEditor::Draw()
    {
        if (!manager) return false;
        bool resetNeeded = false;

        // Compact window for 640x480
        ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(200, 0), ImGuiCond_Always);

        ImGuiWindowFlags flags = ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoResize;

        if (!ImGui::Begin("Materials", nullptr, flags))
        {
            ImGui::End();
            return false;
        }

        // Material selector (compact)
        const uint matCount = manager->GetMaterialCount();
        const char* currentName = (selectedIndex < kNamedCount) ? kMatNames[selectedIndex] : "Custom";

        ImGui::SetNextItemWidth(-1);
        if (ImGui::BeginCombo("##mat", currentName, ImGuiComboFlags_HeightSmall))
        {
            for (uint i = 0; i < matCount; i++)
            {
                if (ImGui::Selectable(kMatNames[i < kNamedCount ? i : kNamedCount - 1], selectedIndex == i))
                {
                    if (bufferDirty) CommitBuffer(selectedIndex);
                    LoadBuffer(i);
                }
            }
            ImGui::EndCombo();
        }

        ImGui::Separator();

        // Properties (compact)
        if (DrawMaterialProperties())
        {
            CommitBuffer(selectedIndex);
            resetNeeded = true;
        }

        ImGui::End();
        return resetNeeded;
    }

    bool MaterialEditor::DrawMaterialProperties()
    {
        bool changed = false;

        // Albedo (compact color picker)
        float col[3] = { editBuffer.albedo.x, editBuffer.albedo.y, editBuffer.albedo.z };
        ImGui::Text("Albedo");
        ImGui::SetNextItemWidth(-1);
        if (ImGui::ColorEdit3("##alb", col, ImGuiColorEditFlags_NoInputs))
        {
            editBuffer.albedo = float3(col[0], col[1], col[2]);
            changed = true;
        }

        // Roughness
        ImGui::Text("Rough");
        ImGui::SetNextItemWidth(-1);
        if (ImGui::SliderFloat("##r", &editBuffer.roughness, 0.0f, 1.0f, "%.2f"))
            changed = true;

        // Anisotropy (only show if non-zero to save space)
        if (editBuffer.anisotropy != 0.0f || ImGui::TreeNode("Aniso"))
        {
            if (editBuffer.anisotropy == 0.0f) ImGui::TreePop();

            ImGui::SetNextItemWidth(-1);
            if (ImGui::SliderFloat("##a", &editBuffer.anisotropy, -1.0f, 1.0f, "%.2f"))
                changed = true;
        }

        // Metallic
        ImGui::Text("Metal");
        ImGui::SetNextItemWidth(-1);
        if (ImGui::SliderFloat("##m", &editBuffer.metallic, 0.0f, 1.0f, "%.2f"))
            changed = true;

        // F0 (only for metals)
        if (editBuffer.metallic > 0.5f)
        {
            float f0[3] = { editBuffer.F0.x, editBuffer.F0.y, editBuffer.F0.z };
            ImGui::Text("F0");
            ImGui::SetNextItemWidth(-1);
            if (ImGui::ColorEdit3("##f0", f0, ImGuiColorEditFlags_NoInputs))
            {
                editBuffer.F0 = float3(f0[0], f0[1], f0[2]);
                changed = true;
            }

            if (DrawF0Presets()) changed = true;
        }

        // Transparency
        ImGui::Text("Trans");
        ImGui::SetNextItemWidth(-1);
        if (ImGui::SliderFloat("##t", &editBuffer.transparency, 0.0f, 1.0f, "%.2f"))
            changed = true;

        // IOR (only if transparent)
        if (editBuffer.transparency > 0.01f)
        {
            ImGui::Text("IOR");
            ImGui::SetNextItemWidth(-1);
            if (ImGui::SliderFloat("##ior", &editBuffer.ior, 1.0f, 2.5f, "%.2f"))
                changed = true;
        }

        ImGui::Separator();
        DrawMaterialPreview();

        return changed;
    }

    bool MaterialEditor::DrawF0Presets()
    {
        bool changed = false;

        ImGui::Text("F0:");

        // Vertical list for small screen
        if (ImGui::Button("Gold", ImVec2(-1, 0))) {
            editBuffer.F0 = BRDF::MetalF0::Gold;
            changed = true;
        }
        if (ImGui::Button("Silver", ImVec2(-1, 0))) {
            editBuffer.F0 = BRDF::MetalF0::Silver;
            changed = true;
        }
        if (ImGui::Button("Copper", ImVec2(-1, 0))) {
            editBuffer.F0 = BRDF::MetalF0::Copper;
            changed = true;
        }
        if (ImGui::Button("Aluminum", ImVec2(-1, 0))) {
            editBuffer.F0 = BRDF::MetalF0::Aluminum;
            changed = true;
        }

        return changed;
    }

    void MaterialEditor::DrawMaterialPreview() const
    {
        float3 disp = (editBuffer.metallic > 0.5f) ? editBuffer.F0 : editBuffer.albedo;

        ImGui::ColorButton("##prev",
            ImVec4(disp.x, disp.y, disp.z, 1.0f),
            ImGuiColorEditFlags_NoTooltip,
            ImVec2(-1, 16));
    }

    void MaterialEditor::Tooltip(const char* text)
    {
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", text);
    }
}