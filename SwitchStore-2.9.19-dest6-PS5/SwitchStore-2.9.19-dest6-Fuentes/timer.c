
#include <assert.h>
#include <stdio.h>
struct {unsigned online,status_fails,force_inproc,inproc_started,inproc_tried,svc_sent_ms,upd_apply_sent,last_svc_try;} app;
unsigned now,g_job, sent, fallback;
unsigned SDL_GetTicks(void){return now;}
void request_start_service(void){sent++;app.last_svc_try=app.svc_sent_ms=now;}
void try_start_inproc_service(void){fallback++;app.inproc_tried=1;}
void step(void){if (!g_job && app.online == 0 && app.status_fails >= 1 && !app.force_inproc &&
            !app.inproc_started && !app.inproc_tried && !app.svc_sent_ms && !app.upd_apply_sent &&
            (app.last_svc_try == 0 || now - app.last_svc_try > 6000)) {
            request_start_service();
        }
        /* diagnostics hook: /data/switchstore.conf "inproc=1" runs the bundled
           service in-process instead of using elfldr */
        if (app.force_inproc && !app.inproc_tried && !app.upd_apply_sent) try_start_inproc_service();
        /* the loader took the payload but no service came up: fall back to the
           in-process copy (only when /data is writable from the sandbox) */
        if (!g_job && app.online == 0 && !app.inproc_tried && app.svc_sent_ms &&
            !app.upd_apply_sent && (unsigned int)(SDL_GetTicks() - app.svc_sent_ms) >= 10000) {
            try_start_inproc_service();
        }

        }
int main(void){
 app.status_fails=1;
 for(now=1;now<=10000;now++)step();
 assert(sent==1 && fallback==0);
 step(); assert(sent==1 && fallback==1);
 for(;now<=30000;now++)step();
 assert(sent==1 && fallback==1);
 app.online=1;app.inproc_tried=0;app.svc_sent_ms=0;
 step();assert(sent==1 && fallback==1);
 puts("OK: single send; fallback at 10s; no duplicate on success");
}
