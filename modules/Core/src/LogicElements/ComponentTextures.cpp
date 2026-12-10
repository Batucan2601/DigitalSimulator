#include <core/LogicElements/LogicElementBase.h>
#include <core/Component.h>
#include <core/LogicElements/ComponentTextures.h>
#include <core/Util/Paths.h>
#include <core/appSettings.h>

namespace LogicElements
{
    std::map<CircuitElements::ComponentType, Texture> logicElementTextures;
    std::shared_ptr<std::vector<CircuitElements::ComponentInfo>> componentInfoList;
    void init_OutlinedLogicTextures();
    void init_FilledLogicTextures();
     
    void comptextures_init_logicTextures()
    {
        init_OutlinedLogicTextures();
        init_FilledLogicTextures();

        componentInfoList = std::make_shared<std::vector<CircuitElements::ComponentInfo>>();
        componentInfoList->push_back(CircuitElements::ComponentInfo("AND Gate", CircuitElements::ComponentType::AND,
                                         &logicElementTextures[CircuitElements::ComponentType::AND],
                                         &logicElementTextures[CircuitElements::ComponentType::AND_FILLED]));
        componentInfoList->push_back(CircuitElements::ComponentInfo("OR Gate", CircuitElements::ComponentType::OR,
                                         &logicElementTextures[CircuitElements::ComponentType::OR],
                                         &logicElementTextures[CircuitElements::ComponentType::OR_FILLED]));
        componentInfoList->push_back(CircuitElements::ComponentInfo("NOT Gate", CircuitElements::ComponentType::NOT,
                                         &logicElementTextures[CircuitElements::ComponentType::NOT],
                                         &logicElementTextures[CircuitElements::ComponentType::NOT_FILLED]));
        componentInfoList->push_back(CircuitElements::ComponentInfo("XOR Gate", CircuitElements::ComponentType::XOR,
                                         &logicElementTextures[CircuitElements::ComponentType::XOR],
                                         &logicElementTextures[CircuitElements::ComponentType::XOR_FILLED]));
        componentInfoList->push_back(CircuitElements::ComponentInfo("XAND Gate", CircuitElements::ComponentType::XAND,
                                         &logicElementTextures[CircuitElements::ComponentType::XAND],
                                         &logicElementTextures[CircuitElements::ComponentType::XAND_FILLED]));
         componentInfoList->push_back(CircuitElements::ComponentInfo("XNOR Gate", CircuitElements::ComponentType::XNOR,
                                         &logicElementTextures[CircuitElements::ComponentType::XNOR],
                                         &logicElementTextures[CircuitElements::ComponentType::XNOR_FILLED]));
        componentInfoList->push_back(CircuitElements::ComponentInfo("INPUT0 Gate", CircuitElements::ComponentType::INPUT_0,
                                         &logicElementTextures[CircuitElements::ComponentType::INPUT_0],
                                         &logicElementTextures[CircuitElements::ComponentType::INPUT_0]));
        componentInfoList->push_back(CircuitElements::ComponentInfo("INPUT1 Gate", CircuitElements::ComponentType::INPUT_1,
                                         &logicElementTextures[CircuitElements::ComponentType::INPUT_1],
                                         &logicElementTextures[CircuitElements::ComponentType::INPUT_1]));
         componentInfoList->push_back(CircuitElements::ComponentInfo("NOR Gate", CircuitElements::ComponentType::NOR,
                                         &logicElementTextures[CircuitElements::ComponentType::NOR],
                                         &logicElementTextures[CircuitElements::ComponentType::NOR]));
        componentInfoList->push_back(CircuitElements::ComponentInfo("CLK", CircuitElements::ComponentType::CLK,
                                         &logicElementTextures[CircuitElements::ComponentType::CLK],
                                         &logicElementTextures[CircuitElements::ComponentType::CLK]));
        componentInfoList->push_back(CircuitElements::ComponentInfo("Mux", CircuitElements::ComponentType::MUX,
                                         &logicElementTextures[CircuitElements::ComponentType::MUX],
                                         &logicElementTextures[CircuitElements::ComponentType::MUX]));
        componentInfoList->push_back(CircuitElements::ComponentInfo("OUTPUT", CircuitElements::ComponentType::OUTPUT,
                                         &logicElementTextures[CircuitElements::ComponentType::OUTPUT],
                                         &logicElementTextures[CircuitElements::ComponentType::OUTPUT]));
    }

    // Tools-panel icon for the output probe. There is no artwork for it, so it is drawn here
    // (the canvas draws the probe itself, with its current value: see LogicElementsDraw).
    static Texture2D makeOutputIcon()
    {
        const int size = 256;
        Image img = GenImageColor(size, size, BLANK);
        ImageDrawCircle(&img, size / 2, size / 2, 90, GREEN);
        ImageDrawCircleLines(&img, size / 2, size / 2, 90, BLACK);
        ImageDrawCircleLines(&img, size / 2, size / 2, 89, BLACK);
        ImageDrawText(&img, "OUT", size / 2 - 50, size / 2 - 20, 40, BLACK);
        Texture2D tex = LoadTextureFromImage(img);
        UnloadImage(img);
        return tex;
    }
    Texture2D compTexture_getTexture(CircuitElements::ComponentType type )
    {
        return logicElementTextures[type];
    }
    static Texture2D loadAsset(const std::string& relativePath)
    {
        std::string full_path = Paths::asset(relativePath);
        return LoadTexture(full_path.c_str());
    }

    void init_OutlinedLogicTextures()
    {
        using CT = CircuitElements::ComponentType;
        const std::string folder = "gates/outlined_gates/";
        logicElementTextures[CT::AND] = loadAsset(folder + "newand.png");
        logicElementTextures[CT::OR] = loadAsset(folder + "newor.png");
        logicElementTextures[CT::NOT] = loadAsset(folder + "not.png");
        logicElementTextures[CT::XOR] = loadAsset(folder + "xor.png");
        logicElementTextures[CT::XNOR] = loadAsset(folder + "xnor.png");
        // TODO: there is no NAND (XAND) / NOR artwork yet ("xand.png" is actually an XOR shape).
        // Reuse the AND / OR shapes so these gates are visible and in the right family.
        logicElementTextures[CT::XAND] = loadAsset(folder + "newand.png");
        logicElementTextures[CT::NOR] = loadAsset(folder + "newor.png");
        logicElementTextures[CT::INPUT_0] = loadAsset(folder + "0.png");
        logicElementTextures[CT::INPUT_1] = loadAsset(folder + "1.png");
        logicElementTextures[CT::CLK] = loadAsset(folder + "clk.png");
        logicElementTextures[CT::OUTPUT] = makeOutputIcon();
        // MUX has a single texture (the filled one, loaded below) for both canvas and Tools panel.
    }

    void init_FilledLogicTextures()
    {
        using CT = CircuitElements::ComponentType;
        const std::string folder = "gates/filled_gates/";
        logicElementTextures[CT::AND_FILLED] = loadAsset(folder + "and.png");
        logicElementTextures[CT::OR_FILLED] = loadAsset(folder + "or.png");
        logicElementTextures[CT::NOT_FILLED] = loadAsset(folder + "not.png");
        logicElementTextures[CT::XAND_FILLED] = loadAsset(folder + "and.png");  // TODO: NAND artwork
        logicElementTextures[CT::XOR_FILLED] = loadAsset(folder + "xor.png");
        logicElementTextures[CT::XNOR_FILLED] = loadAsset(folder + "xnor.png");
        logicElementTextures[CT::MUX] = loadAsset(folder + "mux.png");
    }

    void comptextures_unload_logicTextures()
    {
        for (auto& entry : logicElementTextures)
        {
            if (entry.second.id != 0)
            {
                UnloadTexture(entry.second);
            }
        }
        logicElementTextures.clear();
        componentInfoList.reset();
    }
}