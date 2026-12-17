/* vk-lift S35 PGO, use / plain build: bit 0x200 has nothing to write here. Same call site as the gen build, so
 * radv_BeginCommandBuffer keeps the CFG the profile was taken on. */
void radv_vklift_pgo_tick(void);

void
radv_vklift_pgo_tick(void)
{
}
