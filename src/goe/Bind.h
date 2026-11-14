#pragma once

// Shared helpers for the Garden of Eden natives ported from the MIT-licensed v8.0 source
// (Copyright (c) 2023 GELUXRUM, LarannKiar). Signatures follow the GardenOfEden*.psc files this
// mod ships; where those differ from v8.0, the shipped script wins because the VM refuses a
// native whose parameter list does not match the script.
namespace goevr::goe
{
    using VM = RE::BSScript::IVirtualMachine;

    // Not callable from tasklets: the VM runs every call on the main thread, which the engine
    // state these natives read and write requires.
    inline constexpr bool kMainThread = false;

    inline constexpr const char* kGardenOfEden = "GardenOfEden";
    inline constexpr const char* kGardenOfEden2 = "GardenOfEden2";

    // Binds a native that reads one value from a form, returning the value type's default
    // (0, false, None, "") when the form is None. a_read is a captureless lambda.
    template <class Form, class Read>
    void bindField(VM& a_vm, const char* a_script, const char* a_name, Read)
    {
        a_vm.BindNativeMethod(a_script, a_name, +[](std::monostate, Form* a_form) {
            using Result = std::invoke_result_t<Read, const Form&>;
            return a_form ? Read{}(*a_form) : Result{};
        }, kMainThread);
    }

    // Papyrus has no unsigned or narrow integers; every Int crosses as a signed 32-bit value.
    template <class T>
    constexpr std::int32_t toInt(T a_value) noexcept
    {
        return static_cast<std::int32_t>(a_value);
    }

    void bindFormNatives(VM& a_vm);
    void bindAliasNatives(VM& a_vm);
    void bindReferenceNatives(VM& a_vm);
    void bindPlayerNatives(VM& a_vm);
    void bindVatsNatives(VM& a_vm);
    void bindSearchNatives(VM& a_vm);
    void bindStringNatives(VM& a_vm);
}
