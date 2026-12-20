SECTIONS
{
    HIDDEN(__romPos = 0);
    game_flow_ROM_START = __romPos;
    game_flow_VRAM = ADDR(.game_flow);
    .game_flow 0x8008F6C0 : AT(game_flow_ROM_START)
    {
        FILL(0x00000000);
        game_flow_RODATA_START = .;
        BAG2_build/decomp/game_flow_retail/build/BAG2_build/decomp/game_flow_retail/generated_src/game_flow.c.o(.rodata);
        game_flow_RODATA_END = .;
        game_flow_RODATA_SIZE = ABSOLUTE(game_flow_RODATA_END - game_flow_RODATA_START);
        game_flow_TEXT_START = .;
        BAG2_build/decomp/game_flow_retail/build/BAG2_build/decomp/game_flow_retail/generated_src/game_flow.c.o(.text);
        game_flow_TEXT_END = .;
        game_flow_TEXT_SIZE = ABSOLUTE(game_flow_TEXT_END - game_flow_TEXT_START);
        game_flow_DATA_START = .;
        BAG2_build/decomp/game_flow_retail/build/BAG2_build/decomp/game_flow_retail/generated_src/game_flow.c.o(.data);
        game_flow_DATA_END = .;
        game_flow_DATA_SIZE = ABSOLUTE(game_flow_DATA_END - game_flow_DATA_START);
    }
    game_flow_bss_VRAM = ADDR(.game_flow_bss);
    .game_flow_bss (NOLOAD) :
    {
        FILL(0x00000000);
        game_flow_BSS_START = .;
        BAG2_build/decomp/game_flow_retail/build/BAG2_build/decomp/game_flow_retail/generated_src/game_flow.c.o(.bss);
        game_flow_BSS_END = .;
        game_flow_BSS_SIZE = ABSOLUTE(game_flow_BSS_END - game_flow_BSS_START);
    }
    __romPos += SIZEOF(.game_flow);
    __romPos = ALIGN(__romPos, 16);
    game_flow_ROM_END = __romPos;
    game_flow_VRAM_END = .;

    game_flow_data_ROM_START = __romPos;
    game_flow_data_VRAM = ADDR(.game_flow_data);
    .game_flow_data 0x8009E920 : AT(game_flow_data_ROM_START)
    {
        FILL(0x00000000);
        game_flow_data_DATA_START = .;
        BAG2_build/decomp/game_flow_retail/build/BAG2_build/decomp/game_flow_retail/asm/data/game_flow.data.s.o(.data);
        game_flow_data_DATA_END = .;
        game_flow_data_DATA_SIZE = ABSOLUTE(game_flow_data_DATA_END - game_flow_data_DATA_START);
    }
    game_flow_data_bss_VRAM = ADDR(.game_flow_data_bss);
    .game_flow_data_bss (NOLOAD) :
    {
        FILL(0x00000000);
        game_flow_data_BSS_START = .;
        BAG2_build/decomp/game_flow_retail/build/BAG2_build/decomp/game_flow_retail/asm/data/game_flow.bss.s.o(.bss);
        game_flow_data_BSS_END = .;
        game_flow_data_BSS_SIZE = ABSOLUTE(game_flow_data_BSS_END - game_flow_data_BSS_START);
    }
    __romPos += SIZEOF(.game_flow_data);
    __romPos = ALIGN(__romPos, 16);
    game_flow_data_ROM_END = __romPos;
    game_flow_data_VRAM_END = .;

    /DISCARD/ :
    {
        *(*);
    }
}
