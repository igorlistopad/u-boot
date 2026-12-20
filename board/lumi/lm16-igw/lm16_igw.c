// SPDX-License-Identifier: GPL-2.0+

#include <button.h>
#include <command.h>
#include <dm.h>
#include <env.h>
#include <init.h>
#include <stdio.h>
#include <asm/arch/clock.h>
#include <asm/arch/crm_regs.h>
#include <asm/arch/imx-regs.h>
#include <asm/arch/sys_proto.h>
#include <asm/global_data.h>
#include <asm/mach-imx/boot_mode.h>

DECLARE_GLOBAL_DATA_PTR;

int dram_init(void)
{
	gd->ram_size = imx_ddr_size();

	return 0;
}

static void setup_gpmi_nand(void)
{
	setup_gpmi_io_clk(MXC_CCM_CS2CDR_ENFC_CLK_PODF(0) |
			  MXC_CCM_CS2CDR_ENFC_CLK_PRED(3) |
			  MXC_CCM_CS2CDR_ENFC_CLK_SEL_DQP(3));
}

int board_init(void)
{
	if (IS_ENABLED(CONFIG_NAND_MXS))
		setup_gpmi_nand();

	return 0;
}

static void env_ubi_volume_create(const char *volume)
{
	run_commandf("ubi check %s || ubi create %s %x",
		     volume, volume, CONFIG_ENV_SIZE);
}

int board_late_init(void)
{
	struct udevice *dev;

	if (IS_ENABLED(CONFIG_CMD_BMODE))
		add_board_boot_modes(NULL);

	/* Create missing UBI environment volumes. */
	env_ubi_volume_create(CONFIG_ENV_UBI_VOLUME);
	env_ubi_volume_create(CONFIG_ENV_UBI_VOLUME_REDUND);

	/* Save the defaults if no valid environment was loaded. */
	if (gd->flags & GD_FLG_ENV_DEFAULT)
		env_save();

	/* Ignore the saved environment for this boot if the button is held. */
	if (IS_ENABLED(CONFIG_BUTTON) &&
	    !button_get_by_label("mode", &dev) &&
	    button_get_state(dev) == BUTTON_ON) {
		puts("Button pressed, using default environment\n");
		env_set_default(NULL, 0);
	}

	/* Start Fastboot for UUU recovery after a USB SDP boot. */
	if (IS_ENABLED(CONFIG_CMD_FASTBOOT) && is_boot_from_usb()) {
		puts("USB boot detected, starting Fastboot\n");
		env_set("bootcmd", "fastboot usb 0");
		env_set("bootdelay", "0");
	}

	return 0;
}
