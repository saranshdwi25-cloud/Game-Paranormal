#pragma once
#include "controller.h"
#include "../hunting_gadgets/emf_metre/emf.h"
#include "../hunting_gadgets/ir_thermometer/ir_thermometer.h"

enum class GadgetType {
    None = 0,
    EMFReader = 1,
    IRThermometer = 2,
    UVFlashlight = 3,
    DOTSProjector = 4
};

class Interaction {
public:
    GadgetType activeGadget = GadgetType::EMFReader;

    void syncGadgetState(EMFReader& emf, IRThermometer& irTherm) const {
        emf.setEquipped(activeGadget == GadgetType::EMFReader);
        irTherm.setEquipped(activeGadget == GadgetType::IRThermometer);
    }

    void selectGadget(GadgetType type, EMFReader& emf, IRThermometer& irTherm) {
        if (type == GadgetType::None) return;
        activeGadget = type;
        syncGadgetState(emf, irTherm);
    }

    // Cycles cleanly between EMF METER -> IR THERMOMETER -> EMF METER
    void cycleGadget(EMFReader& emf, IRThermometer& irTherm) {
        if (activeGadget == GadgetType::EMFReader) {
            activeGadget = GadgetType::IRThermometer;
        } else if (activeGadget == GadgetType::IRThermometer) {
            activeGadget = GadgetType::UVFlashlight;
        } else if (activeGadget == GadgetType::UVFlashlight) {
            activeGadget = GadgetType::DOTSProjector;
        } else {
            activeGadget = GadgetType::EMFReader;
        }
        syncGadgetState(emf, irTherm);
    }

    bool isEMFEquipped() const {
        return activeGadget == GadgetType::EMFReader;
    }

    bool isIRThermometerEquipped() const {
        return activeGadget == GadgetType::IRThermometer;
    }

    bool isUVFlashlightEquipped() const {
        return activeGadget == GadgetType::UVFlashlight;
    }
    bool isDOTSProjectorEquipped() const {
        return activeGadget == GadgetType::DOTSProjector;
    }
};
