const COUNT: usize = 47;
static REAL: [AtomicUsize; COUNT] = [const { AtomicUsize::new(0) }; COUNT];
static SYSTEM: AtomicUsize = AtomicUsize::new(0);

extern "system" fn unavailable() -> usize { 0 }

unsafe extern "system" fn resolve(index: usize) -> usize {
    unsafe {
        let mut module = SYSTEM.load(Acquire);
        if module == 0 {
            let mut path = [0u16; 300];
            let n = GetSystemDirectoryW(path.as_mut_ptr(), 260) as usize;
            if n > 0 && n < 260 {
                for (i, c) in b"\\hid.dll".iter().enumerate() { path[n + i] = *c as u16; }
                module = LoadLibraryW(path.as_ptr()) as usize;
                SYSTEM.store(module, Release);
            }
        }
        let mut found = 0;
        if module != 0 { found = GetProcAddress(module as H, NAMES[index].as_ptr()) as usize; }
        if found == 0 { found = unavailable as *const () as usize; }
        REAL[index].store(found, Release);
        found
    }
}

#[unsafe(naked)]
extern "system" fn pass_on() {
    naked_asm!(
        "lea r10, [rip + {real}]",
        "mov r10, [r10 + rax*8]",
        "test r10, r10",
        "jz 2f",
        "jmp r10",
        "2:",
        "push rcx", "push rdx", "push r8", "push r9",
        "sub rsp, 0x68",
        "movups [rsp + 0x20], xmm0", "movups [rsp + 0x30], xmm1",
        "movups [rsp + 0x40], xmm2", "movups [rsp + 0x50], xmm3",
        "mov ecx, eax",
        "call {resolve}",
        "movups xmm0, [rsp + 0x20]", "movups xmm1, [rsp + 0x30]",
        "movups xmm2, [rsp + 0x40]", "movups xmm3, [rsp + 0x50]",
        "add rsp, 0x68",
        "pop r9", "pop r8", "pop rdx", "pop rcx",
        "jmp rax",
        real = sym REAL, resolve = sym resolve,
    )
}

macro_rules! forward {
    ($($i:literal $n:ident)*) => {
        static NAMES: [&[u8]; COUNT] = [$(concat!(stringify!($n), "\0").as_bytes()),*];
        $(#[unsafe(naked)] #[unsafe(no_mangle)]
          pub extern "system" fn $n() { naked_asm!("mov eax, {i}", "jmp {go}", i = const $i, go = sym pass_on) })*
    };
}
forward! {
    0 HidD_FlushQueue
    1 HidD_FreePreparsedData
    2 HidD_GetAttributes
    3 HidD_GetConfiguration
    4 HidD_GetFeature
    5 HidD_GetHidGuid
    6 HidD_GetIndexedString
    7 HidD_GetInputReport
    8 HidD_GetManufacturerString
    9 HidD_GetMsGenreDescriptor
    10 HidD_GetNumInputBuffers
    11 HidD_GetPhysicalDescriptor
    12 HidD_GetPreparsedData
    13 HidD_GetProductString
    14 HidD_GetSerialNumberString
    15 HidD_Hello
    16 HidD_SetConfiguration
    17 HidD_SetFeature
    18 HidD_SetNumInputBuffers
    19 HidD_SetOutputReport
    20 HidP_GetButtonArray
    21 HidP_GetButtonCaps
    22 HidP_GetCaps
    23 HidP_GetData
    24 HidP_GetExtendedAttributes
    25 HidP_GetLinkCollectionNodes
    26 HidP_GetScaledUsageValue
    27 HidP_GetSpecificButtonCaps
    28 HidP_GetSpecificValueCaps
    29 HidP_GetUsageValue
    30 HidP_GetUsageValueArray
    31 HidP_GetUsages
    32 HidP_GetUsagesEx
    33 HidP_GetValueCaps
    34 HidP_GetVersionInternal
    35 HidP_InitializeReportForID
    36 HidP_MaxDataListLength
    37 HidP_MaxUsageListLength
    38 HidP_SetButtonArray
    39 HidP_SetData
    40 HidP_SetScaledUsageValue
    41 HidP_SetUsageValue
    42 HidP_SetUsageValueArray
    43 HidP_SetUsages
    44 HidP_TranslateUsagesToI8042ScanCodes
    45 HidP_UnsetUsages
    46 HidP_UsageListDifference
}

