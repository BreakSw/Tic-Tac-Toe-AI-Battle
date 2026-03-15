program TTT_PROG {
    version TTT_VERS {
        int TTT_INIT(void) = 1;
        int TTT_MOVE(int) = 2;
        int TTT_AI_MOVE(void) = 3;
        int TTT_GET_CELL(int) = 4;
    } = 1;
} = 0x12345678;