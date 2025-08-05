/* See LICENSE file for copyright and license details. */

#include <fe310/plic.h>
#include <fe310/spi.h>

#include "mcp2515/err.h"
#include "mcp2515/spi.h"
#include "mcp2515/vendor.h"

extern volatile Spi *mcp2515_spi;
extern SpiCs mcp2515_cs;

int
mcp2515_spi_write(u8 addr, u8 byte)
{
	spi_cs_lo(mcp2515_spi, mcp2515_cs);
	spi_xfer(mcp2515_spi, MCP2515_CMD_WRITE);
	spi_xfer(mcp2515_spi, addr);
	spi_xfer(mcp2515_spi, byte);
	spi_cs_hi(mcp2515_spi, mcp2515_cs);
	return MCP2515_OK;
}

int
mcp2515_spi_write_buf(u8 addr, const u8 *buf, u8 n)
{
	spi_cs_lo(mcp2515_spi, mcp2515_cs);
	spi_xfer(mcp2515_spi, MCP2515_CMD_WRITE);
	spi_xfer(mcp2515_spi, addr);
	spi_xfers(mcp2515_spi, buf, NULL, n);
	spi_cs_hi(mcp2515_spi, mcp2515_cs);
	return MCP2515_OK;
}

int
mcp2515_spi_read(u8 addr, u8 *val)
{
	spi_cs_lo(mcp2515_spi, mcp2515_cs);
	spi_xfer(mcp2515_spi, MCP2515_CMD_READ);
	spi_xfer(mcp2515_spi, addr);
	*val = spi_xfer(mcp2515_spi, 0xFF);
	spi_cs_hi(mcp2515_spi, mcp2515_cs);
	return MCP2515_OK;
}

int
mcp2515_spi_read_buf(u8 addr, u8 *buf, u8 n)
{
	spi_cs_lo(mcp2515_spi, mcp2515_cs);
	spi_xfer(mcp2515_spi, MCP2515_CMD_READ);
	spi_xfer(mcp2515_spi, addr);
	spi_xfers(mcp2515_spi, NULL, buf, n);
	spi_cs_hi(mcp2515_spi, mcp2515_cs);
	return MCP2515_OK;
}

int
mcp2515_spi_bitmod(u8 addr, u8 mask, u8 byte)
{
	spi_cs_lo(mcp2515_spi, mcp2515_cs);
	spi_xfer(mcp2515_spi, MCP2515_CMD_BIT_MODIFY);
	spi_xfer(mcp2515_spi, addr);
	spi_xfer(mcp2515_spi, mask);
	spi_xfer(mcp2515_spi, byte);
	spi_cs_hi(mcp2515_spi, mcp2515_cs);
	return MCP2515_OK;
}

int
mcp2515_spi_load_tx_buf(u8 inst, const u8 *buf, u8 n)
{
	spi_cs_lo(mcp2515_spi, mcp2515_cs);
	spi_xfer(mcp2515_spi, inst);
	spi_xfers(mcp2515_spi, buf, NULL, n);
	spi_cs_hi(mcp2515_spi, mcp2515_cs);
	return MCP2515_OK;
}

int
mcp2515_spi_rts(u8 inst)
{
	spi_cs_lo(mcp2515_spi, mcp2515_cs);
	spi_xfer(mcp2515_spi, MCP2515_CMD_RTS | inst);
	spi_cs_hi(mcp2515_spi, mcp2515_cs);
	return MCP2515_OK;
}

int
mcp2515_spi_read_rx_buf(u8 inst, u8 *buf, u8 n)
{
	spi_cs_lo(mcp2515_spi, mcp2515_cs);
	spi_xfer(mcp2515_spi, inst);
	spi_xfers(mcp2515_spi, NULL, buf, n);
	spi_cs_hi(mcp2515_spi, mcp2515_cs);
	return MCP2515_OK;
}

int
mcp2515_spi_status(u8 *status)
{
	spi_cs_lo(mcp2515_spi, mcp2515_cs);
	spi_xfer(mcp2515_spi, MCP2515_CMD_READ_STATUS);
	*status = spi_xfer(mcp2515_spi, 0xFF);
	spi_cs_hi(mcp2515_spi, mcp2515_cs);
	return MCP2515_OK;
}

int
mcp2515_spi_rx_status(u8 *rx_status)
{
	spi_cs_lo(mcp2515_spi, mcp2515_cs);
	spi_xfer(mcp2515_spi, MCP2515_CMD_RX_STATUS);
	*rx_status = spi_xfer(mcp2515_spi, 0xFF);
	spi_cs_hi(mcp2515_spi, mcp2515_cs);
	return MCP2515_OK;
}

int
mcp2515_spi_reset(void)
{
	spi_cs_lo(mcp2515_spi, mcp2515_cs);
	spi_xfer(mcp2515_spi, MCP2515_CMD_RESET);
	spi_cs_hi(mcp2515_spi, mcp2515_cs);
	return MCP2515_OK;
}
