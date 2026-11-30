/*
 * isotp_fsm.c
 *
 *  Created on: Oct 9, 2025
 *      Author: VHEMaster
 */

#include "isotp_fsm.h"
#include "isotp_private.h"
#include "can.h"

#define ISOTP_MESSAGE_TYPE_MASK   0xF0
#define ISOTP_MESSAGE_TYPE_SF     0x00
#define ISOTP_MESSAGE_TYPE_FF     0x10
#define ISOTP_MESSAGE_TYPE_FC     0x30
#define ISOTP_MESSAGE_TYPE_CF     0x20

#define ISOTP_FLOW_STATUS_MASK    0x0F
#define ISOTP_FLOW_STATUS_CTS     0x00
#define ISOTP_FLOW_STATUS_WT      0x01
#define ISOTP_FLOW_STATUS_OVF     0x02

#define ISOTP_SF_FF_DATALEN_MASK  0x0F
#define ISOTP_CF_SN_MASK          0x0F

static error_t isotp_fsm_idle(isotp_ctx_t *ctx);
static error_t isotp_fsm_rx_sf_ff(isotp_ctx_t *ctx);
static error_t isotp_fsm_rx_fc(isotp_ctx_t *ctx);
static error_t isotp_fsm_rx_fc_ovf(isotp_ctx_t *ctx);
static error_t isotp_fsm_rx_cf(isotp_ctx_t *ctx);
static error_t isotp_fsm_rx_cplt(isotp_ctx_t *ctx);
static error_t isotp_fsm_tx_sf_ff(isotp_ctx_t *ctx);
static error_t isotp_fsm_tx_wait_fc(isotp_ctx_t *ctx);
static error_t isotp_fsm_tx_cf(isotp_ctx_t *ctx);

void isotp_fsm(isotp_ctx_t *ctx)
{
  error_t err;

  while(true) {
    err = E_AGAIN;
    switch(ctx->state) {
      case ISOTP_STATE_IDLE:
        err = isotp_fsm_idle(ctx);
        break;
      case ISOTP_STATE_RX_SF_FF:
        err = isotp_fsm_rx_sf_ff(ctx);
        break;
      case ISOTP_STATE_RX_FC:
        err = isotp_fsm_rx_fc(ctx);
        break;
      case ISOTP_STATE_RX_FC_OVF:
        err = isotp_fsm_rx_fc_ovf(ctx);
        break;
      case ISOTP_STATE_RX_CF:
        err = isotp_fsm_rx_cf(ctx);
        break;
      case ISOTP_STATE_RX_CPLT:
        err = isotp_fsm_rx_cplt(ctx);
        break;
      case ISOTP_STATE_TX_SF_FF:
        err = isotp_fsm_tx_sf_ff(ctx);
        break;
      case ISOTP_STATE_TX_WAIT_FC:
        err = isotp_fsm_tx_wait_fc(ctx);
        break;
      case ISOTP_STATE_TX_CF:
        err = isotp_fsm_tx_cf(ctx);
        break;
      default:
        break;
    }

    if(ctx->state_prev != ctx->state) {
      ctx->state_prev = ctx->state;
      ctx->state_time = time_now_us();
    }

    if(err == E_AGAIN) {
      continue;
    }
    break;
  }
}


static error_t isotp_fsm_idle(isotp_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    if(!ctx->data_upstream.ready && isotp_frame_has_data(&ctx->frame_fifo_upstream)) {
      ctx->local_error_code = ISOTP_MAX;
      ctx->state = ISOTP_STATE_RX_SF_FF;
      err = E_AGAIN;
      break;
    }

    if(ctx->data_downstream.ready && isotp_frame_get_free_space(&ctx->frame_fifo_downstream)) {
      ctx->local_error_code = ISOTP_MAX;
      ctx->state = ISOTP_STATE_TX_SF_FF;
      err = E_AGAIN;
      break;
    }
  } while(0);

  return err;
}

static error_t isotp_fsm_rx_sf_ff(isotp_ctx_t *ctx)
{
  error_t err = E_OK;
  isotp_fc_t *fc;
  isotp_data_t *data;
  isotp_frame_t *frame_rx;
  isotp_frame_fifo_t *frame_fifo_rx;

  uint8_t fcd;
  uint32_t datalen;
  uint32_t datalen_ex;
  uint16_t framelen;
  uint32_t read;
  uint32_t p;

  do {
    fc = &ctx->flowcontrol;
    data = &ctx->data_upstream;
    frame_fifo_rx = &ctx->frame_fifo_upstream;

    read = frame_fifo_rx->read;
    frame_rx = &frame_fifo_rx->buffer[read];
    framelen = frame_rx->length;

    fcd = frame_rx->payload[0] & ISOTP_MESSAGE_TYPE_MASK;
    data->id = frame_rx->id;

    if(framelen >= 1) {
      if(fcd == ISOTP_MESSAGE_TYPE_SF) {
        if(framelen >= 2) {
          datalen = frame_rx->payload[0] & ISOTP_SF_FF_DATALEN_MASK;
          datalen_ex = frame_rx->payload[1];

          if(framelen <= ISOTP_FRAME_CLASSIC_LEN && datalen == 0) {
            ctx->local_error_code = ISOTP_WRONG_DL;
          } else if(framelen > ISOTP_FRAME_CLASSIC_LEN && datalen != 0) {
            ctx->local_error_code = ISOTP_WRONG_DL;
          } else {
            if(datalen == 0) {
              datalen = datalen_ex;
              p = 2;
            } else {
              p = 1;
            }

            if(p == 2 && datalen < ISOTP_FRAME_CLASSIC_LEN) {
              ctx->local_error_code = ISOTP_WRONG_DL;
            } else if(datalen != 0) {
              if(framelen >= datalen + p) {
                if(datalen <= ISOTP_PAYLOAD_LEN_MAX) {
                  memcpy(data->payload, &frame_rx->payload[p], datalen);
                  data->length = datalen;
                  data->ready = true;

                  ctx->local_error_code = ISOTP_OK;
                } else {
                  ctx->state = ISOTP_STATE_RX_FC_OVF;
                  err = E_AGAIN;
                }
              } else {
                ctx->local_error_code = ISOTP_WRONG_DL;
              }
            } else {
              ctx->local_error_code = ISOTP_WRONG_DL;
            }
          }
        } else {
          ctx->local_error_code = ISOTP_WRONG_DL;
        }
      } else if(fcd == ISOTP_MESSAGE_TYPE_FF) {
        if((ctx->config.format == CAN_FRAME_FORMAT_CLASSIC && framelen == ctx->frame_len_max) ||
            (ctx->config.format == CAN_FRAME_FORMAT_FDCAN && framelen >= ISOTP_FRAME_CLASSIC_LEN)) {
          datalen = frame_rx->payload[0] & ISOTP_SF_FF_DATALEN_MASK;
          datalen <<= 8;
          datalen |= frame_rx->payload[1];
          if(datalen == 0) {
            memcpy(&datalen, &frame_rx->payload[2], sizeof(uint32_t));
            datalen = __REV(datalen);
            p = 6;
          } else {
            p = 2;
          }

          ctx->frame_rx_dl = framelen;
          if(p == 6 && datalen < (1u << 12u)) {
            ctx->local_error_code = ISOTP_WRONG_DL;
          } else if(datalen < framelen - p) {
            ctx->local_error_code = ISOTP_WRONG_DL;
          } else if(datalen <= ISOTP_PAYLOAD_LEN_MAX) {
            framelen = framelen - p;
            fc->sn = 1;
            fc->pos = framelen;
            fc->left = datalen - framelen;

            memcpy(data->payload, &frame_rx->payload[p], framelen);
            data->length = datalen;

            ctx->state = ISOTP_STATE_RX_FC;
            err = E_AGAIN;

          } else {
            ctx->state = ISOTP_STATE_RX_FC_OVF;
            err = E_AGAIN;
          }
        } else {
          ctx->local_error_code = ISOTP_INVALID_FL;
        }
      } else {
        ctx->local_error_code = ISOTP_UNEXPECTED_PDU;
      }
    } else {
      ctx->local_error_code = ISOTP_INVALID_FL;
    }

    if(++read >= ISOTP_FRAME_FIFO_LEN) {
      read = 0;
    }
    frame_fifo_rx->read = read;

  } while(0);

  if(ctx->local_error_code < ISOTP_MAX) {
    ctx->data_upstream.error_code_counter[ctx->local_error_code]++;
    ctx->state = ISOTP_STATE_IDLE;
    ctx->error_code = ctx->local_error_code;
    isotp_call_error_callback(ctx);
    err = E_AGAIN;
  }

  return err;
}

static error_t isotp_fsm_rx_fc_ovf(isotp_ctx_t *ctx)
{
  error_t err = E_OK;
  isotp_frame_t *frame_tx;
  isotp_frame_fifo_t *frame_fifo_tx;

  uint32_t write;
  time_us_t now;

  do {
    now = time_now_us();
    frame_fifo_tx = &ctx->frame_fifo_downstream;

    if(isotp_frame_get_free_space(frame_fifo_tx)) {
      write = frame_fifo_tx->write;
      frame_tx = &frame_fifo_tx->buffer[write];

      frame_tx->payload[0] = ISOTP_MESSAGE_TYPE_FC;
      frame_tx->payload[0] |= ISOTP_FLOW_STATUS_OVF;
      frame_tx->payload[1] = 0;
      frame_tx->payload[2] = 0;
      frame_tx->format = ctx->config.format;
      frame_tx->length = 3;

      if(++write >= ISOTP_FRAME_FIFO_LEN) {
        write = 0;
      }
      frame_fifo_tx->write = write;
    } else if(time_diff(now, ctx->state_time) > ctx->config.timeout) {
      ctx->local_error_code = ISOTP_TIMEOUT_AS;
      ctx->data_upstream.error_code_counter[ctx->local_error_code]++;
    } else {
      break;
    }

    ctx->local_error_code = ISOTP_RX_OVERFLOW;

  } while(0);

  if(ctx->local_error_code < ISOTP_MAX) {
    ctx->data_upstream.error_code_counter[ctx->local_error_code]++;
    ctx->state = ISOTP_STATE_IDLE;
    ctx->error_code = ctx->local_error_code;
    isotp_call_error_callback(ctx);
    err = E_AGAIN;
  }

  return err;
}

static error_t isotp_fsm_rx_fc(isotp_ctx_t *ctx)
{
  error_t err = E_OK;
  isotp_fc_t *fc;
  isotp_frame_t *frame_tx;
  isotp_frame_fifo_t *frame_fifo_tx;
  isotp_frame_fifo_t *frame_fifo_rx;

  uint8_t bs;
  uint32_t st;
  uint32_t write;
  uint32_t read;
  time_us_t now;

  do {
    now = time_now_us();
    frame_fifo_rx = &ctx->frame_fifo_upstream;
    if(!isotp_frame_has_data(frame_fifo_rx)) {
      frame_fifo_tx = &ctx->frame_fifo_downstream;
      if(isotp_frame_get_free_space(frame_fifo_tx)) {
        write = frame_fifo_tx->write;
        frame_tx = &frame_fifo_tx->buffer[write];
        fc = &ctx->flowcontrol;

        bs = ctx->config.upstream_block_size;
        st = ctx->config.upstream_min_separation_time;

        fc->bn = 0;
        fc->bs = bs;
        fc->safc = false;
        fc->separation_time = ctx->config.upstream_min_separation_time;

        if(st >= 100 && st < 1000) {
          st = st / 100 + 0xF0;
        } else if(st < 128 * TIME_US_IN_MS) {
          st = st / TIME_US_IN_MS;
        } else {
          st = 0;
        }

        frame_tx->payload[0] = ISOTP_MESSAGE_TYPE_FC;
        frame_tx->payload[0] |= ISOTP_FLOW_STATUS_CTS;
        frame_tx->payload[1] = bs;
        frame_tx->payload[2] = st;
        frame_tx->format = ctx->config.format;
        frame_tx->length = 3;

        if(++write >= ISOTP_FRAME_FIFO_LEN) {
          write = 0;
        }
        frame_fifo_tx->write = write;

        ctx->state = ISOTP_STATE_RX_CF;
        err = E_AGAIN;
      } else if(time_diff(now, ctx->state_time) > ctx->config.timeout) {
        ctx->local_error_code = ISOTP_TIMEOUT_AS;
      }
    } else {
      read = frame_fifo_rx->read;
      if(++read >= ISOTP_FRAME_FIFO_LEN) {
        read = 0;
      }
      frame_fifo_rx->read = read;

      ctx->local_error_code = ISOTP_UNEXPECTED_PDU;
    }

  } while(0);

  if(ctx->local_error_code < ISOTP_MAX) {
    ctx->data_upstream.error_code_counter[ctx->local_error_code]++;
    ctx->state = ISOTP_STATE_IDLE;
    ctx->error_code = ctx->local_error_code;
    isotp_call_error_callback(ctx);
    err = E_AGAIN;
  }

  return err;
}

static error_t isotp_fsm_rx_cf(isotp_ctx_t *ctx)
{
  error_t err = E_OK;
  isotp_fc_t *fc;
  isotp_data_t *data;
  isotp_frame_t *frame_rx;
  isotp_frame_fifo_t *frame_fifo_rx;
  time_us_t now;

  uint8_t fcd;
  uint16_t sn;
  uint16_t sn_fc;
  uint16_t sn_ex;
  uint16_t framelen;
  uint16_t datalen;
  uint32_t datalenmin;
  uint32_t pos;
  uint32_t left;
  uint32_t read;

  time_delta_us_t tsgap;
  time_delta_us_t st;

  do {
    fc = &ctx->flowcontrol;
    data = &ctx->data_upstream;
    frame_fifo_rx = &ctx->frame_fifo_upstream;
    now = time_now_us();

    if(fc->left == 0) {
      data->ready = true;
      fc->safc = false;
      ctx->state = ISOTP_STATE_RX_CPLT;
      err = E_AGAIN;
    } else if(fc->bs != 0 && fc->bn >= fc->bs) {
      ctx->state = ISOTP_STATE_RX_FC;
      err = E_AGAIN;
    } else if(isotp_frame_has_data(frame_fifo_rx)) {
      read = frame_fifo_rx->read;
      frame_rx = &frame_fifo_rx->buffer[read];
      framelen = frame_rx->length;

      if(framelen >= 1) {
        fcd = frame_rx->payload[0] & ISOTP_MESSAGE_TYPE_MASK;
        if(fcd == ISOTP_MESSAGE_TYPE_CF && frame_rx->id == data->id) {
          st = fc->separation_time;
          tsgap = ctx->config.upstream_separation_time_gap;
          sn_fc = fc->sn;
          sn = frame_rx->payload[0] & ISOTP_CF_SN_MASK;
          sn_ex = sn_fc & ISOTP_CF_SN_MASK;
          pos = fc->pos;
          left = fc->left;
          datalenmin = ctx->frame_rx_dl;
          datalen = datalenmin - 1;
          if(framelen <= datalenmin) {
            if(left < datalen) {
              datalen = left;
              datalenmin = datalen + 1;
            }

            if(framelen >= datalenmin) {
              if(!fc->safc || st <= tsgap || time_diff(now, ctx->state_time) >= (st - tsgap)) {
                if(sn == sn_ex) {
                  memcpy(&data->payload[pos], &frame_rx->payload[1], datalen);

                  fc->pos = pos + datalen;
                  fc->left = left - datalen;
                  fc->sn = sn_fc + 1;
                  fc->bn++;
                  fc->safc = true;

                  ctx->state_time = now;
                  err = E_AGAIN;
                } else {
                  ctx->local_error_code = ISOTP_WRONG_SN;
                }
              } else {
                ctx->local_error_code = ISOTP_STMIN_VIOLATION;
              }
            } else {
              ctx->data_upstream.error_code_counter[ISOTP_INVALID_FL]++;
            }
          } else {
            ctx->data_upstream.error_code_counter[ISOTP_INVALID_FL]++;
          }
        } else {
          ctx->local_error_code = ISOTP_UNEXPECTED_PDU;
        }
      } else {
        ctx->data_upstream.error_code_counter[ISOTP_INVALID_FL]++;
      }

      if(++read >= ISOTP_FRAME_FIFO_LEN) {
        read = 0;
      }
      frame_fifo_rx->read = read;

    } else if(time_diff(now, ctx->state_time) > ctx->config.timeout) {
      ctx->local_error_code = ISOTP_TIMEOUT_CR;
    }

  } while(0);

  if(ctx->local_error_code < ISOTP_MAX) {
    ctx->data_upstream.error_code_counter[ctx->local_error_code]++;
    ctx->state = ISOTP_STATE_IDLE;
    ctx->error_code = ctx->local_error_code;
    isotp_call_error_callback(ctx);
    err = E_AGAIN;
  }

  return err;
}

static error_t isotp_fsm_rx_cplt(isotp_ctx_t *ctx)
{
  error_t err = E_OK;
  isotp_data_t *data;
  isotp_frame_t *frame_rx;
  isotp_frame_fifo_t *frame_fifo_rx;
  time_us_t now;

  uint8_t fcd;
  uint32_t read;

  do {
    data = &ctx->data_upstream;
    frame_fifo_rx = &ctx->frame_fifo_upstream;
    now = time_now_us();

    if(data->ready == false) {
      ctx->local_error_code = ISOTP_OK;
    } else if(isotp_frame_has_data(frame_fifo_rx)) {
      read = frame_fifo_rx->read;
      frame_rx = &frame_fifo_rx->buffer[read];

      fcd = frame_rx->payload[0] & ISOTP_MESSAGE_TYPE_MASK;
      if(fcd == ISOTP_MESSAGE_TYPE_CF) {
        data->ready = false;
        ctx->local_error_code = ISOTP_UNEXPECTED_PDU;

        if(++read >= ISOTP_FRAME_FIFO_LEN) {
          read = 0;
        }
        frame_fifo_rx->read = read;
      }
    } else if(time_diff(now, ctx->state_time) > ctx->config.timeout) {
      data->ready = false;
      ctx->local_error_code = ISOTP_TIMEOUT_AR;
    }

  } while(0);

  if(ctx->local_error_code < ISOTP_MAX) {
    ctx->data_upstream.error_code_counter[ctx->local_error_code]++;
    ctx->state = ISOTP_STATE_IDLE;
    ctx->error_code = ctx->local_error_code;
    isotp_call_error_callback(ctx);
    err = E_AGAIN;
  }

  return err;
}

static error_t isotp_fsm_tx_sf_ff(isotp_ctx_t *ctx)
{
  error_t err = E_OK;
  isotp_fc_t *fc;
  isotp_data_t *data;
  isotp_frame_t *frame;
  isotp_frame_fifo_t *frame_fifo;

  uint32_t datalen;
  uint32_t dl_rev;
  uint16_t msglen;
  uint32_t write;
  uint32_t framelen;
  uint32_t p;
  time_us_t now;

  do {
    now = time_now_us();
    data = &ctx->data_downstream;
    datalen = data->length;
    msglen = data->length;

    frame_fifo = &ctx->frame_fifo_downstream;
    write = frame_fifo->write;
    frame = &frame_fifo->buffer[write];

    fc = &ctx->flowcontrol;

    if(isotp_frame_get_free_space(frame_fifo)) {
      if(datalen <= ctx->frame_len_max - 1 && datalen <= ISOTP_FRAME_FD_LEN - 2) {
        msglen = datalen;
        frame->payload[0] = ISOTP_MESSAGE_TYPE_SF;
        if(datalen < 8) {
          frame->payload[0] |= datalen & ~ISOTP_MESSAGE_TYPE_MASK;
          p = 1;
        } else {
          frame->payload[1] = datalen;
          p = 2;
        }
        frame->length = msglen + p;
        frame->format = ctx->config.format;
        err = can_minimum_message_length(frame->format, frame->length, &framelen);
        BREAK_IF_ACTION(err != E_OK, ctx->local_error_code = ISOTP_INTERNAL_FAULT);

        memcpy(&frame->payload[p], data->payload, msglen);
        if(framelen > frame->length) {
          memset(&frame->payload[frame->length], 0u, framelen - frame->length);
          frame->length = framelen;
        }

        if(++write >= ISOTP_FRAME_FIFO_LEN) {
          write = 0;
        }
        frame_fifo->write = write;
        ctx->local_error_code = ISOTP_OK;
      } else {
        frame->payload[0] = ISOTP_MESSAGE_TYPE_FF;
        if(datalen < (1u << 12u)) {
          frame->payload[0] |= (datalen >> 8) & ~ISOTP_MESSAGE_TYPE_MASK;
          frame->payload[1] = datalen & 0xFF;
          p = 2;
        } else {
          frame->payload[1] = 0;
          dl_rev = __REV(datalen);
          memcpy(&frame->payload[2], &dl_rev, sizeof(uint32_t));
          p = 6;
        }
        msglen = ctx->frame_len_max - p;
        frame->format = ctx->config.format;
        frame->length = ctx->frame_len_max;
        memcpy(&frame->payload[p], data->payload, msglen);

        if(++write >= ISOTP_FRAME_FIFO_LEN) {
          write = 0;
        }
        frame_fifo->write = write;

        fc->left = datalen - msglen;
        fc->pos = msglen;
        fc->sn = 1;

        ctx->state = ISOTP_STATE_TX_WAIT_FC;
      }
    } else if(time_diff(now, ctx->state_time) > ctx->config.timeout) {
      ctx->local_error_code = ISOTP_TIMEOUT_AS;
    }
  } while(0);

  if(ctx->local_error_code < ISOTP_MAX) {
    ctx->data_downstream.error_code_counter[ctx->local_error_code]++;
    ctx->data_downstream.ready = false;
    ctx->state = ISOTP_STATE_IDLE;
    ctx->error_code = ctx->local_error_code;
    isotp_call_error_callback(ctx);
    err = E_AGAIN;
  }

  return err;
}

static error_t isotp_fsm_tx_wait_fc(isotp_ctx_t *ctx)
{
  error_t err = E_OK;
  isotp_fc_t *fc;
  isotp_frame_t *frame_rx;
  isotp_frame_fifo_t *frame_fifo_rx;
  time_us_t now;

  uint8_t fcd;
  uint8_t fs;
  uint8_t bs;
  uint8_t st;
  uint16_t framelen;
  uint32_t read;

  do {
    frame_fifo_rx = &ctx->frame_fifo_upstream;
    now = time_now_us();

    if(isotp_frame_has_data(frame_fifo_rx)) {
      fc = &ctx->flowcontrol;
      read = frame_fifo_rx->read;
      frame_rx = &frame_fifo_rx->buffer[read];
      framelen = frame_rx->length;

      fcd = frame_rx->payload[0] & ISOTP_MESSAGE_TYPE_MASK;
      fs = frame_rx->payload[0] & ISOTP_FLOW_STATUS_MASK;

      if(++read >= ISOTP_FRAME_FIFO_LEN) {
        read = 0;
      }
      frame_fifo_rx->read = read;

      if(framelen >= 1) {
        if(fcd == ISOTP_MESSAGE_TYPE_FC) {
          if(framelen >= 3) {
            if(fs == ISOTP_FLOW_STATUS_CTS) {
              bs = frame_rx->payload[1];
              st = frame_rx->payload[2];

              fc->bn = 0;
              fc->bs = bs;
              fc->safc = false;

              if(st > 0x00 && st <= 0x7F) {
                fc->separation_time = st * TIME_US_IN_MS + 100;
              } else if(st >= 0xF1 && st <= 0xF9) {
                fc->separation_time = (st - 0xF0) * 100 + 100;
              } else if(st == 0x00) {
                fc->separation_time = 0;
              } else {
                fc->separation_time = 127 * TIME_US_IN_MS;
              }

              ctx->state = ISOTP_STATE_TX_CF;
              err = E_AGAIN;
            }  else if(fs == ISOTP_FLOW_STATUS_WT) {
              ctx->state_time = now;
            } else if(fs == ISOTP_FLOW_STATUS_OVF) {
              ctx->local_error_code = ISOTP_RX_OVERFLOW;
            } else {
              ctx->local_error_code = ISOTP_INVALID_FS;
            }
          } else {
            ctx->data_downstream.error_code_counter[ISOTP_INVALID_FL]++;
          }
        } else {
          ctx->data_downstream.error_code_counter[ISOTP_IGNORED_PDU]++;
        }
      } else {
        ctx->data_downstream.error_code_counter[ISOTP_INVALID_FL]++;
      }
    } else if(time_diff(now, ctx->state_time) > ctx->config.timeout) {
      ctx->local_error_code = ISOTP_TIMEOUT_BS;
    }

  } while(0);

  if(ctx->local_error_code < ISOTP_MAX) {
    ctx->data_downstream.error_code_counter[ctx->local_error_code]++;
    ctx->data_downstream.ready = false;
    ctx->state = ISOTP_STATE_IDLE;
    ctx->error_code = ctx->local_error_code;
    isotp_call_error_callback(ctx);
    err = E_AGAIN;
  }

  return err;
}

static error_t isotp_fsm_tx_cf(isotp_ctx_t *ctx)
{
  error_t err = E_OK;
  isotp_fc_t *fc;
  isotp_data_t *data;
  isotp_frame_t *frame;
  isotp_frame_t *frame_rx;
  isotp_frame_fifo_t *frame_fifo;
  isotp_frame_fifo_t *frame_fifo_rx;
  time_us_t now;

  uint16_t msglen;
  uint16_t left;
  uint16_t pos;
  uint16_t sn;
  uint32_t framelen;
  uint32_t read;
  uint32_t write;
  uint8_t fcd;
  uint8_t fs;

  do {
    data = &ctx->data_downstream;

    frame_fifo_rx = &ctx->frame_fifo_upstream;
    frame_fifo = &ctx->frame_fifo_downstream;
    write = frame_fifo->write;
    fc = &ctx->flowcontrol;

    while(true) {
      now = time_now_us();

      if(fc->left == 0) {
        ctx->local_error_code = ISOTP_OK;
        break;
      } else if(fc->bs != 0 && fc->bn >= fc->bs) {
        ctx->state = ISOTP_STATE_TX_WAIT_FC;
        break;
      } else if(isotp_frame_has_data(frame_fifo_rx)) {
        read = frame_fifo_rx->read;
        frame_rx = &frame_fifo_rx->buffer[read];
        framelen = frame_rx->length;

        fcd = frame_rx->payload[0] & ISOTP_MESSAGE_TYPE_MASK;
        fs = frame_rx->payload[0] & ISOTP_FLOW_STATUS_MASK;

        if(++read >= ISOTP_FRAME_FIFO_LEN) {
          read = 0;
        }
        frame_fifo_rx->read = read;

        if(framelen >= 1) {
          if(fcd == ISOTP_MESSAGE_TYPE_FC) {
            if(framelen >= 3) {
              if(fs == ISOTP_FLOW_STATUS_OVF) {
                if(ctx->config.downstream_pass_early_ovf) {
                  ctx->local_error_code = ISOTP_RX_OVERFLOW;
                  break;
                }
              }
            } else {
              ctx->data_downstream.error_code_counter[ISOTP_INVALID_FL]++;
            }
          }
          ctx->data_downstream.error_code_counter[ISOTP_IGNORED_PDU]++;
        } else {
          ctx->data_downstream.error_code_counter[ISOTP_INVALID_FL]++;
        }
        continue;
      }

      if(isotp_frame_get_free_space(frame_fifo)) {
        if(fc->separation_time == 0 || fc->safc == false || time_diff(now, ctx->state_time) >= fc->separation_time) {
          frame = &frame_fifo->buffer[write];

          pos = fc->pos;
          left = fc->left;
          sn = fc->sn;

          msglen = ctx->frame_len_max - 1;
          if(left < msglen) {
            msglen = left;
          }

          frame->payload[0] = ISOTP_MESSAGE_TYPE_CF;
          frame->payload[0] |= sn & ISOTP_CF_SN_MASK;
          frame->format = ctx->config.format;
          frame->length = msglen + 1;
          memcpy(&frame->payload[1], &data->payload[pos], msglen);

          err = can_minimum_message_length(frame->format, frame->length, &framelen);
          BREAK_IF_ACTION(err != E_OK, ctx->local_error_code = ISOTP_INTERNAL_FAULT);

          if(framelen > frame->length) {
            memset(&frame->payload[frame->length], 0u, framelen - frame->length);
            frame->length = framelen;
          }

          if(++write >= ISOTP_FRAME_FIFO_LEN) {
            write = 0;
          }
          frame_fifo->write = write;

          fc->left = left - msglen;
          fc->pos = pos + msglen;
          fc->sn = sn + 1;
          fc->bn++;
          fc->safc = true;
          ctx->state_time = now;

          continue;
        } else {
          break;
        }
      } else if(time_diff(now, ctx->state_time) > ctx->config.timeout) {
        ctx->local_error_code = ISOTP_TIMEOUT_AS;
      }
      break;
    }
  } while(0);

  if(ctx->local_error_code < ISOTP_MAX) {
    ctx->data_downstream.error_code_counter[ctx->local_error_code]++;
    ctx->data_downstream.ready = false;
    ctx->state = ISOTP_STATE_IDLE;
    ctx->error_code = ctx->local_error_code;
    isotp_call_error_callback(ctx);
    err = E_AGAIN;
  }

  return err;
}
