/* See LICENSE file for copyright and license details. */

#ifndef MCP2515_SPI_H
#define MCP2515_SPI_H

#include <stdint.h>

#define MCP2515_STATUS_RX0IF_BIT 0x01u
#define MCP2515_STATUS_RX1IF_BIT 0x02u
#define MCP2515_STATUS_TXREQB0_BIT 0x04u
#define MCP2515_STATUS_TX0IF_BIT 0x08u
#define MCP2515_STATUS_TXREQB1_BIT 0x10u
#define MCP2515_STATUS_TX1IF_BIT 0x20u
#define MCP2515_STATUS_TXREQB2_BIT 0x40u
#define MCP2515_STATUS_TX2IF_BIT 0x80u

int mcp2515_spi_write(uint8_t addr, uint8_t byte);
int mcp2515_spi_write_buf(uint8_t addr, const uint8_t *buf, uint8_t n);
int mcp2515_spi_read(uint8_t addr, uint8_t *val);
int mcp2515_spi_read_buf(uint8_t addr, uint8_t *buf, uint8_t n);
int mcp2515_spi_bitmod(uint8_t addr, uint8_t mask, uint8_t byte);
int mcp2515_spi_load_tx_buf(uint8_t inst, const uint8_t *buf, uint8_t n);
int mcp2515_spi_rts(uint8_t inst);
int mcp2515_spi_read_rx_buf(uint8_t inst, uint8_t *buf, uint8_t n);
int mcp2515_spi_status(uint8_t *status);
int mcp2515_spi_rx_status(uint8_t *rx_status);
int mcp2515_spi_reset(void);

#endif /* MCP2515_SPI_H */
