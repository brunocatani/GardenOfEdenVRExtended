#pragma once

namespace goevr
{
    // Binds the Garden of Eden natives this plugin implements to the GardenOfEden, GardenOfEden2,
    // GardenOfEden3 and GardenOfEdenEvents scripts. Called by F4SE's Papyrus registration.
    bool bindNatives(RE::BSScript::IVirtualMachine* a_vm);
}
