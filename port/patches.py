"""The few places where the game's C only worked because of how the PS1 behaves. The files in src/ stay as they are (they must keep
matching the original); these small changes are made to a copy while building for PC. (file, old text, new text)"""
PATCHES = [
    # calls that left a value in a register by accident
    ('src/matched/func_80060468.c', 'extern void PlayXaTrack(void);', 'extern void PlayXaTrack(int);'),
    ('src/matched/func_80060468.c', 'PlayXaTrack();', 'PlayXaTrack(a);'), ('src/matched/func_80060468.c', 'PlayMusicOnce(char a)', 'PlayMusicOnce(int a)'), # the number goes up to 214: too big for a char
    ('src/matched/func_80060490.c', 'extern void PlayXaTrack(void);', 'extern void PlayXaTrack(int);'),
    ('src/matched/func_80060490.c', 'PlayXaTrack();', 'PlayXaTrack(a);'), ('src/matched/func_80060490.c', 'PlayMusicLooped(char a)', 'PlayMusicLooped(int a)'),
    ('src/matched/func_800289A0.c', 'if (func_8002CEB4(p->mdl, &cam->m2, &v) != 0 &&', 'if (((int *)&v)[2] != 0 &&'),
    # waiting for something that happens "in the background" on PS1: here it happens inside pc_wait_flip()
    ('src/matched/func_800786B4.c', 'do ; while (gFlipReady == one);', 'extern void pc_wait_flip(void); do pc_wait_flip(); while (gFlipReady == one);'),
    ('src/matched/func_8005DEFC.c', 'while (gFlipReady == 1) {\n', 'while (gFlipReady == 1) {\n        extern void pc_wait_flip(void); pc_wait_flip();\n'),
    # a deliberate stop for the PS1 debugger
    ('src/matched/func_8005EA94.c', '__asm__ volatile(".word 0x0001000D");', ''),
    ('src/ovl_fmv/func_800E47A8.c', 'extern int StCdIntrFlag;', '#define StCdIntrFlag pc_no_flag\nstatic int pc_no_flag;'),
    # known to the rest of the game by another name
    ('src/matched/func_80060034.c', 'void XaEndCallback(int intr) {', 'void func_80060160(int intr) {'),
    # returned the result by accident as well
    ('src/matched/func_8003C270.c', 'void LoadModelFile(', 'int LoadModelFile('),
    ('src/matched/func_8003C270.c', 'extern void RegisterTextures(', 'extern int RegisterTextures('),
    ('src/matched/func_8003C270.c', '    RegisterTextures(b, c);', '    return RegisterTextures(b, c);'),
]
# these four files are assembly only; port/draw/small.c has them in C
SKIP = {'func_80020150', 'func_80020288', 'func_800203BC', 'func_800203F0'}
