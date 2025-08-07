/* See LICENSE file for copyright and license details. */

#ifndef MCP2515_API_H
#define MCP2515_API_H

#include <stdbool.h>
#include <stdint.h>

#define MCP2515_CAN_EFF_FLAG 0x80000000u
#define MCP2515_CAN_RTR_FLAG 0x40000000u

#define MCP2515_CAN_SFF_MSK 0x000007FFU
#define MCP2515_CAN_EFF_MSK 0x1FFFFFFFU

enum mcp2515_txb {
	MCP2515_TXB0 = 0,
	MCP2515_TXB1,
	MCP2515_TXB2,
	MCP2515_TXBX,
};

enum mcp2515_rxb {
	MCP2515_RXB0 = 0,
	MCP2515_RXB1,
	MCP2515_RXBX,
};

enum mcp2515_filter {
	MCP2515_RXF0 = 0,
	MCP2515_RXF1,
	MCP2515_RXF2,
	MCP2515_RXF3,
	MCP2515_RXF4,
	MCP2515_RXF5,
};

enum mcp2515_mask {
	MCP2515_RXM0 = 0,
	MCP2515_RXM1,
};

enum mcp2515_mode {
	MCP2515_MODE_NORMAL = 0x00u,
	MCP2515_MODE_SLEEP = 0x20u,
	MCP2515_MODE_LOOPBACK = 0x40u,
	MCP2515_MODE_LISTEN_ONLY = 0x60u,
	MCP2515_MODE_CONFIG = 0x80u,
};

typedef uint32_t mcp2515_can_id;

struct mcp2515_can_frame {
	mcp2515_can_id id;
	uint8_t dlc;
	uint8_t data[8] __attribute__((aligned(8)));
};

int mcp2515_reset(void);
int mcp2515_config(uint8_t cnf1, uint8_t cnf2, uint8_t cnf3);
int mcp2515_mode(enum mcp2515_mode mode);
int mcp2515_tx(enum mcp2515_txb txb, const struct mcp2515_can_frame *cf);
int mcp2515_rx(enum mcp2515_rxb rxb, struct mcp2515_can_frame *cf);
int mcp2515_filter(enum mcp2515_filter filter, const mcp2515_can_id id);
int mcp2515_mask(enum mcp2515_mask mask, const mcp2515_can_id id);

static inline uint8_t
mcp2515_prep_cnf1(uint8_t brp, uint8_t sjw)
{
	return (brp & 0x3f) | ((sjw & 0x03) << 6);
}

static inline uint8_t
mcp2515_prep_cnf2(uint8_t prseg, uint8_t phseg1, bool sam, bool btlmode)
{
	return (prseg & 0x07) | ((phseg1 & 0x07) << 3) |
		(sam ? 0x40 : 0x00) | (btlmode ? 0x80 : 0x00);
}

static inline uint8_t
mcp2515_prep_cnf3(uint8_t phseg2, bool wakfil, bool sof)
{
	return (phseg2 & 0x07) | (wakfil ? 0x40 : 0x00) | (sof ? 0x80 : 0x00);
}

#endif /* MCP2515_API_H */
