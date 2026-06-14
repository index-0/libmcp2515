/* See LICENSE file for copyright and license details. */

#include <string.h>

#include "driver/spi_master.h"
#include "esp_log.h"

#include "mcp2515/err.h"
#include "mcp2515/spi.h"
#include "mcp2515/vendor.h"

extern spi_device_handle_t mcp2515_spi_handle;

static SemaphoreHandle_t spi_mutex;
static const char *TAG = "mcp2515_spi";

__attribute__((constructor))
static void mcp2515_spi_mutex_init(void)
{
	spi_mutex = xSemaphoreCreateMutex();
	configASSERT(spi_mutex != NULL);
}

static int
spi_xfer(const uint8_t *tx, uint8_t *rx, size_t n)
{
	spi_transaction_t t = {
		.length = n * 8,
		.flags  = 0,
	};

	if (!xSemaphoreTake(spi_mutex, portMAX_DELAY))
		return MCP2515_EIO;

	if (n <= 4) {
		t.flags = SPI_TRANS_USE_TXDATA;
		if (rx) t.flags |= SPI_TRANS_USE_RXDATA;
		if (tx) memcpy(t.tx_data, tx, n);
	} else {
		if (tx) t.tx_buffer = tx;
		if (rx) t.rx_buffer = rx;
	}

	esp_err_t ret = spi_device_transmit(mcp2515_spi_handle, &t);

	xSemaphoreGive(spi_mutex);

	if (ret != ESP_OK) {
		ESP_LOGE(TAG, "spi_device_transmit failed: %s",
			esp_err_to_name(ret));
		return MCP2515_EIO;
	}

	if (n <= 4 && rx)
		memcpy(rx, t.rx_data, n);

	return MCP2515_OK;
}

int
mcp2515_spi_write(uint8_t addr, uint8_t byte)
{
	uint8_t tx[3] = { MCP2515_CMD_WRITE, addr, byte };
	return spi_xfer(tx, NULL, sizeof(tx));
}

int
mcp2515_spi_write_buf(uint8_t addr, const uint8_t *buf, uint8_t n)
{
	uint8_t tx[2 + n];
	tx[0] = MCP2515_CMD_WRITE;
	tx[1] = addr;
	memcpy(&tx[2], buf, n);
	return spi_xfer(tx, NULL, 2 + n);
}

int
mcp2515_spi_read(uint8_t addr, uint8_t *val)
{
	enum mcp2515_err err;
	uint8_t tx[3] = { MCP2515_CMD_READ, addr, 0xFF }, rx[3];
	err = spi_xfer(tx, rx, sizeof(tx));
	if (err != MCP2515_OK) return err;
	*val = rx[2];
	return MCP2515_OK;
}

int
mcp2515_spi_read_buf(uint8_t addr, uint8_t *buf, uint8_t n)
{
	enum mcp2515_err err;
	uint8_t tx[2 + n], rx[2 + n];
	tx[0] = MCP2515_CMD_READ;
	tx[1] = addr;
	memset(&tx[2], 0xFF, n);
	err = spi_xfer(tx, rx, 2 + n);
	if (err != MCP2515_OK) return err;
	memcpy(buf, &rx[2], n);
	return MCP2515_OK;
}

int
mcp2515_spi_bitmod(uint8_t addr, uint8_t mask, uint8_t byte)
{
	uint8_t tx[4] = { MCP2515_CMD_BIT_MODIFY, addr, mask, byte };
	return spi_xfer(tx, NULL, sizeof(tx));
}

int
mcp2515_spi_load_tx_buf(uint8_t inst, const uint8_t *buf, uint8_t n)
{
	uint8_t tx[1 + n];
	tx[0] = inst;
	memcpy(&tx[1], buf, n);
	return spi_xfer(tx, NULL, 1 + n);
}

int
mcp2515_spi_rts(uint8_t inst)
{
	uint8_t tx = MCP2515_CMD_RTS | inst;
	return spi_xfer(&tx, NULL, 1);
}

int
mcp2515_spi_read_rx_buf(uint8_t inst, uint8_t *buf, uint8_t n)
{
	enum mcp2515_err err;
	uint8_t tx[1 + n], rx[1 + n];
	tx[0] = inst;
	memset(&tx[1], 0xFF, n);
	err = spi_xfer(tx, rx, 1 + n);
	if (err != MCP2515_OK) return err;
	memcpy(buf, &rx[1], n);
	return MCP2515_OK;
}

int
mcp2515_spi_status(uint8_t *status)
{
	enum mcp2515_err err;
	uint8_t tx[2] = { MCP2515_CMD_READ_STATUS, 0xFF }, rx[2];
	err = spi_xfer(tx, rx, 2);
	if (err != MCP2515_OK) return err;
	*status = rx[1];
	return MCP2515_OK;
}

int
mcp2515_spi_rx_status(uint8_t *rx_status)
{
	enum mcp2515_err err;
	uint8_t tx[2] = { MCP2515_CMD_RX_STATUS, 0xFF }, rx[2];
	err = spi_xfer(tx, rx, 2);
	if (err != MCP2515_OK) return err;
	*rx_status = rx[1];
	return MCP2515_OK;
}

int
mcp2515_spi_reset(void)
{
	uint8_t tx = MCP2515_CMD_RESET;
	return spi_xfer(&tx, NULL, 1);
}
