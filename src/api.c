/* See LICENSE file for copyright and license details. */

#include "mcp2515/api.h"
#include "mcp2515/err.h"
#include "mcp2515/spi.h"
#include "mcp2515/vendor.h"

#define MAX_DLC 8

#define TRY(expr) \
	do { enum mcp2515_err rc = (expr); if (rc) return rc; } while (0)

enum { SIDH = 0, SIDL, EID8, EID0, DLC, DATA, };

static void
prep_id(uint8_t *buf, const mcp2515_can_id id)
{
	if ((id & MCP2515_CAN_EFF_FLAG) != 0) {
		buf[EID0] = id;
		buf[EID8] = id >> 8;
		buf[SIDL] = ((id >> 16) & MCP2515_TXBnSIDL_EID_MSK) |
			MCP2515_TXBnSIDL_EXIDE_BIT |
			(((id >> 18) & 0x07) << 5);
		buf[SIDH] = id >> 21;
	} else {
		buf[EID0] = 0;
		buf[EID8] = 0;
		buf[SIDL] = (id << 5) & MCP2515_TXBnSIDL_SID_MSK;
		buf[SIDH] = id >> 3;
	}
}

static mcp2515_can_id
parse_id(const uint8_t *buf)
{
	mcp2515_can_id id;

	if ((buf[SIDL] & MCP2515_RXBnSIDL_IDE_BIT) != 0) {
		id = buf[EID0];
		id |= buf[EID8] << 8;
		id |= ((buf[SIDL] & MCP2515_RXBnSIDL_EID_MSK) << 16) |
			((buf[SIDL] >> 5) << 18);
		id |= buf[SIDH] << 21;
		id |= MCP2515_CAN_EFF_FLAG;
	} else {
		id = buf[SIDL] >> 5;
		id |= buf[SIDH] << 3;
	}

	return id;
}

static int
set_id_reg(uint8_t reg, mcp2515_can_id id)
{
	uint8_t buf[4];
	prep_id(buf, id);
	return mcp2515_spi_write_buf(reg, buf, sizeof(buf));
}

static inline void
can_frame_unpack(const struct mcp2515_can_frame *cf, uint8_t *buf)
{
	bool is_rtr;
	uint8_t i;

	prep_id(buf, cf->id);

	is_rtr = (cf->id & MCP2515_CAN_RTR_FLAG) != 0;
	buf[DLC] = is_rtr ? (cf->dlc | MCP2515_TXBnDLC_RTR_BIT) : cf->dlc;

	if (is_rtr)
		return;

	for (i = 0; i < cf->dlc; i++)
		buf[DATA + i] = cf->data[i];
}

static inline void
can_frame_pack(const uint8_t *buf, struct mcp2515_can_frame *cf)
{
	uint8_t i;

	*cf = (struct mcp2515_can_frame){0};

	cf->id = parse_id(buf);
	cf->dlc = buf[DLC] & MCP2515_RXBnDLC_DLC_MSK;

	if ((buf[DLC] & MCP2515_RXBnDLC_RTR_BIT) != 0)
		cf->id |= MCP2515_CAN_RTR_FLAG;
	else
		for (i = 0; i < cf->dlc; i++)
			cf->data[i] = buf[DATA + i];
}

static inline bool
is_txb_avail(enum mcp2515_txb txb)
{
	uint8_t status;

	if (mcp2515_spi_status(&status) == MCP2515_OK)
		if (((status & (1 << (2 * txb + 2))) == 0))
			return true;

	return false;
}

static inline bool
is_rxb_avail(enum mcp2515_rxb rxb)
{
	uint8_t status;

	if (mcp2515_spi_status(&status) == MCP2515_OK)
		if ((status & (1 << rxb)) != 0)
			return true;

	return false;
}

static enum mcp2515_txb
find_avail_txb(void)
{
	uint8_t status;

	if (mcp2515_spi_status(&status) != MCP2515_OK)
		return MCP2515_TXBX;

	if ((status & MCP2515_STATUS_TXREQB0_BIT) == 0)
		return MCP2515_TXB0;
	else if ((status & MCP2515_STATUS_TXREQB1_BIT) == 0)
		return MCP2515_TXB1;
	else if ((status & MCP2515_STATUS_TXREQB2_BIT) == 0)
		return MCP2515_TXB2;
	else
		return MCP2515_TXBX;
}

static enum mcp2515_rxb
find_avail_rxb(void)
{
	uint8_t status;

	if (mcp2515_spi_status(&status) != MCP2515_OK)
		return MCP2515_RXBX;

	if ((status & MCP2515_STATUS_RX0IF_BIT) != 0)
		return MCP2515_RXB0;
	else if ((status & MCP2515_STATUS_RX1IF_BIT) != 0)
		return MCP2515_RXB1;
	else
		return MCP2515_RXBX;
}

int
mcp2515_reset(void)
{
	uint8_t i;

	TRY(mcp2515_spi_reset());
	TRY(mcp2515_spi_write(MCP2515_RXBnCTRL_REG(0),
		MCP2515_RXB0CTRL_BUKT_BIT));
	TRY(mcp2515_spi_write(MCP2515_RXBnCTRL_REG(1), 0x00));
	TRY(mcp2515_spi_write(MCP2515_CANINTE_REG,
		MCP2515_CANINT_RX0_BIT | MCP2515_CANINT_RX1_BIT |
		MCP2515_CANINT_ERR_BIT));

	for (i = MCP2515_RXF0; i <= MCP2515_RXF5; i++)
		TRY(mcp2515_filter(i, 0x00));

	return MCP2515_OK;
}

int
mcp2515_mode(enum mcp2515_mode mode)
{
	uint8_t retries = 100;
	uint8_t status;

	TRY(mcp2515_spi_bitmod(MCP2515_CANCTRL_REG,
		MCP2515_CANCTRL_REQOP_MSK, mode));

	do {
		TRY(mcp2515_spi_read(MCP2515_CANSTAT_REG, &status));

		if ((status & MCP2515_CANSTAT_OPMOD_MSK) == mode)
			return MCP2515_OK;

		retries--;
	} while (retries > 0);

	return MCP2515_ETIME;
}

int
mcp2515_config(uint8_t cnf1, uint8_t cnf2, uint8_t cnf3)
{
	uint8_t cnf[3] = {cnf3, cnf2, cnf1};
	return mcp2515_spi_write_buf(MCP2515_CNF3_REG, cnf, 3);
}

int
mcp2515_tx(enum mcp2515_txb txb, const struct mcp2515_can_frame *cf)
{
	uint8_t buf[DATA + MAX_DLC];

	if (cf->dlc > MAX_DLC)
		return MCP2515_EINVAL;

	if (txb < MCP2515_TXBX) {
		if (!is_txb_avail(txb))
			return MCP2515_ENOBUFS;
	} else {
		txb = find_avail_txb();
		if (txb == MCP2515_TXBX)
			return MCP2515_ENOBUFS;
	}

	can_frame_unpack(cf, buf);

	TRY(mcp2515_spi_load_tx_buf(
		MCP2515_CMD_LOAD_TX_BUF_TXBnSIDH(txb), buf,
		(cf->id & MCP2515_CAN_RTR_FLAG) ? DATA : DATA + cf->dlc));

	return mcp2515_spi_rts(1 << txb);
}

int
mcp2515_rx(enum mcp2515_rxb rxb, struct mcp2515_can_frame *cf)
{
	uint8_t buf[DATA + MAX_DLC];

	if (rxb < MCP2515_RXBX) {
		if (!is_rxb_avail(rxb))
			return MCP2515_ENOBUFS;
	} else {
		rxb = find_avail_rxb();
		if (rxb == MCP2515_RXBX)
			return MCP2515_ENOBUFS;
	}

	TRY(mcp2515_spi_read_rx_buf(
		MCP2515_CMD_READ_RX_BUF_RXBnSIDH(rxb), buf, DATA + MAX_DLC));

	if ((buf[DLC] & MCP2515_RXBnDLC_DLC_MSK) > MAX_DLC)
		return MCP2515_EINVAL;

	can_frame_pack(buf, cf);

	return MCP2515_OK;
}

int
mcp2515_filter(enum mcp2515_filter filter, const mcp2515_can_id id)
{
	return set_id_reg(MCP2515_RXFnSIDH_REG(filter), id);
}

int
mcp2515_mask(enum mcp2515_mask mask, const mcp2515_can_id id)
{
	return set_id_reg(MCP2515_RXMnSIDH_REG(mask), id);
}
