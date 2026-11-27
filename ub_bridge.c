#include "config.h"
#include "util/module.h"
#include "util/data/msgreply.h"
#include "util/data/dname.h"
#include "util/log.h"
#include "services/cache/dns.h"
#include <arpa/inet.h>

int cpp_init(void);
void cpp_deinit(void);
void cpp_on_resolved(const char* qname, const char* ip);

static void extract_answers(struct module_qstate* qstate) {
    if (!qstate || !qstate->return_msg || !qstate->return_msg->rep) {
        return;
    }

    struct reply_info* rep = qstate->return_msg->rep;
    char qname_str[LDNS_MAX_DOMAINLEN + 1] = {0};
    dname_str(qstate->qinfo.qname, qname_str);

    for (size_t i = 0; i < rep->an_numrrsets; ++i) {
        struct ub_packed_rrset_key* rrset = rep->rrsets[i];
        uint16_t type = ntohs(rrset->rk.type);

        if (type != LDNS_RR_TYPE_A && type != LDNS_RR_TYPE_AAAA) {
            continue;
        }

        struct packed_rrset_data* data = (struct packed_rrset_data*)rrset->entry.data;
        if (!data) continue;

        for (size_t j = 0; j < data->count; ++j) {
            uint8_t* rdata = data->rr_data[j];
            uint16_t rdlen = ((uint16_t)rdata[0] << 8) | rdata[1];
            char ip_buf[INET6_ADDRSTRLEN] = {0};

            if (type == LDNS_RR_TYPE_A && rdlen == 4) {
                inet_ntop(AF_INET, rdata + 2, ip_buf, sizeof(ip_buf));
            } else if (type == LDNS_RR_TYPE_AAAA && rdlen == 16) {
                inet_ntop(AF_INET6, rdata + 2, ip_buf, sizeof(ip_buf));
            }

            if (ip_buf[0] != '\0') {
                cpp_on_resolved(qname_str, ip_buf);
            }
        }
    }
}

int init(struct module_env* env, int id) {
    (void)env; (void)id;
    if (!cpp_init()) {
        log_err("logger_mod: cpp_init failed");
        return 0;
    }
    log_info("logger_mod: initialized successfully");
    return 1;
}

void deinit(struct module_env* env, int id) {
    (void)env; (void)id;
    cpp_deinit();
}

void operate(struct module_qstate* qstate, enum module_ev event, int id, struct outbound_entry* outbound) {
    (void)outbound;
    if (event == module_event_new || event == module_event_pass) {
        qstate->ext_state[id] = module_wait_module;
        return;
    }
    if (event == module_event_moddone) {
        extract_answers(qstate);
        qstate->ext_state[id] = module_finished;
        return;
    }
    qstate->ext_state[id] = module_error;
}

void inform_super(struct module_qstate* qstate, int id, struct module_qstate* super) {
    (void)qstate; (void)id; (void)super;
}

void clear(struct module_qstate* qstate, int id) {
    (void)qstate; (void)id;
}

size_t get_mem(struct module_env* env, int id) {
    (void)env; (void)id;
    return 0;
}
