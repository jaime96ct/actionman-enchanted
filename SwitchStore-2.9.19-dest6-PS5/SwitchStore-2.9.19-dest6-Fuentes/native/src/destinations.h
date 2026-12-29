// SPDX-License-Identifier: GPL-3.0-or-later
// Destination picker for native Switch Store, 2026-12-28.
#pragma once
#define DEST_CAP 240
static char chosen[2][DEST_CAP] = {"/data/prosperoeden/roms", "/data/prosperoeden/updates"};
static const char *const roots[]={"/data/prosperoeden","/mnt/usb0/prosperoeden","/mnt/usb1/prosperoeden",
    "/mnt/usb0/eden","/mnt/usb1/eden","/data/mariachii","/mnt/usb0/mariachii","/mnt/usb1/mariachii","/data/eglantineps5"};
static const char keys[]="abcdefghijklmnopqrstuvwxyz0123456789/._- ()+";
static char browse_error[180];
static struct {
    int editing, key, upper; char edit[DEST_CAP]; int open, row, browsing, index, count, wp, opt;
    char path[DEST_CAP], draft[2][DEST_CAP], names[512][DEST_CAP];
    const char *error;
} picker;

static int dest_compare(const void *a, const void *b) {
    return strcasecmp((const char *)a, (const char *)b);
}
static void dest_add(const char *name) {
    if (picker.count >= 512 || strlen(name) >= DEST_CAP) return;
    strcpy(picker.names[picker.count++], name);
}
static int dest_pending, dest_valid;
static void dest_list(void) {
    picker.index=picker.count=dest_valid=0;
    picker.error="Leyendo carpetas...";
    dest_pending=1;
}
static void dest_request(void) {
    if (!picker.open || !picker.browsing || !dest_pending || g_job) return;
    dest_pending=0;
    job_t *j=calloc(1,sizeof *j);
    if (j) {
        j->kind=J_FOLDERS;
        strcpy(j->s1,picker.path);
        if (start_job(j)) return;
    }
    picker.error="No se pudo leer el directorio";
}
static void dest_result(job_t *j) {
    if(picker.open && picker.browsing && !dest_pending && !strcmp(j->s1,picker.path)){
        snprintf(browse_error,sizeof browse_error,"%.105s. Cuadrado para escribir la ruta.",j->err[0]?j->err:"No se puede listar la carpeta");
        picker.error=browse_error;
        if(j->folders && j->folders->type==4){
            dest_valid=1;
            picker.error=NULL;
            for(int i=0;i<jlen(j->folders);++i){
                const char *name=jstr(jat(j->folders,i),"");
                if(!*name || strlen(picker.path)+1+strlen(name)>=DEST_CAP) continue;
                if(picker.path[0]) {
                    if(*name=='.' || strchr(name,'/') || strchr(name,92))continue;
                } else if(strcmp(name,"/data") && !(strlen(name)==9 && !strncmp(name,"/mnt/usb",8) && name[8]>='0' && name[8]<='7'))continue;
                if(picker.count==512){picker.error="Solo se muestran 512 carpetas";break;}
                dest_add(name);
            }
            qsort(picker.names,picker.count,sizeof picker.names[0],dest_compare);
        }
    }
    if(j->folders) json_free(j->folders);
}
static int extract_choice=1;
static void dest_open(void) {
    memset(&picker,0,sizeof picker);
    picker.open = 1;
    picker.wp = app.detail_id;
    picker.opt = app.opt_sel;
    memcpy(picker.draft, chosen, sizeof chosen);
}
static void dest_cycle(int direction) {
    const int count=(int)(sizeof roots/sizeof roots[0]);
    const char *tail=picker.row?"updates":"roms";
    char buf[DEST_CAP];
    int i=0;
    for (;i<count;i++){
        snprintf(buf,sizeof buf,"%s/%s",roots[i],tail);
        if (!strcmp(buf,picker.draft[picker.row])) break;
    }
    i=i==count?0:(i+count+direction)%count;
    snprintf(picker.draft[picker.row],DEST_CAP,"%s/%s",roots[i],tail);
}
static char dest_char(int i) {
    char c=keys[i];
    return picker.upper && c>='a' && c<='z' ? (char)(c-'a'+'A') : c;
}
static void dest_edit_input(void) {
    int count=(int)sizeof keys-1;
    int pos=picker.key;
    if(g_hits[PB_B]){picker.editing=0;return;}
    if(g_hits[PB_LEFT])pos--;
    if(g_hits[PB_RIGHT])pos++;
    if(g_hits[PB_DOWN])pos+=11;
    if(g_hits[PB_UP])pos-=11;
    picker.key=(pos+count)%count;
    size_t n=strlen(picker.edit);
    if(g_hits[PB_L1])picker.upper=!picker.upper;
    if(g_hits[PB_R1])picker.edit[0]=0;
    else if(g_hits[PB_X] && n){
        do{n--;}while(n && ((unsigned char)picker.edit[n]&192)==128);
        picker.edit[n]=0;
    }else if(g_hits[PB_A] && n+1<DEST_CAP){
        picker.edit[n]=dest_char(picker.key); picker.edit[n+1]=0;
    }else if(g_hits[PB_Y] && n){
        while(n && picker.edit[n-1]=='/')picker.edit[--n]=0;
        if(n){strcpy(picker.draft[picker.row],picker.edit);picker.editing=0;}
    }
}
static void dest_input(void) {
    if (app.detail_id != picker.wp || app.opt_sel != picker.opt) { picker.open = 0; return; }
    if (picker.editing){dest_edit_input();return;}
    if (!picker.browsing) {
        if(picker.row<2){
            if(g_hits[PB_LEFT] || g_hits[PB_RIGHT]){dest_cycle(g_hits[PB_LEFT]?-1:1);return;}
            if(g_hits[PB_X]){
                strcpy(picker.edit,picker.draft[picker.row]);
                picker.editing=1;picker.key=0;return;
            }
        }
        if (g_hits[PB_B]) { picker.open=0; return; }
        if (g_hits[PB_UP]) picker.row=(picker.row+3)%4;
        if (g_hits[PB_DOWN]) picker.row=(picker.row+1)%4;
        if(picker.row==2){
            if(g_hits[PB_LEFT])extract_choice=1+(extract_choice+1)%3;
            else if(g_hits[PB_RIGHT]||g_hits[PB_A])extract_choice=1+extract_choice%3;
            return;
        }
        if (!g_hits[PB_A]) return;
        if (picker.row == 3) {
            memcpy(chosen, picker.draft, sizeof chosen);
            picker.open=0;
            app.start_dl_queued=1;
        } else {
            picker.browsing=1;
            picker.path[0]=0;
            dest_list();
        }
        return;
    }
    if (g_hits[PB_B]) {
        if (!picker.path[0]) { picker.browsing=0; return; }
        char *s = strrchr(picker.path, '/');
        if (s && (strncmp(picker.path,"/mnt/",5) || s != picker.path+4)) *s=0;
        else picker.path[0]=0;
        dest_list();
        return;
    }
    if (g_hits[PB_X]) {
        strcpy(picker.edit,picker.path[0]?picker.path:picker.draft[picker.row]);
        picker.browsing=0;picker.editing=1;picker.key=0;return;
    }
    if (g_hits[PB_L1])picker.index=picker.index>=9?picker.index-9:0;
    if (g_hits[PB_R1] && picker.count)picker.index=picker.index+9<picker.count?picker.index+9:picker.count-1;
    if (g_hits[PB_UP] && picker.index>0) picker.index--;
    if (g_hits[PB_DOWN] && picker.index+1<picker.count) picker.index++;
    if (g_hits[PB_A] && picker.count) {
        const char *name=picker.names[picker.index];
        if (picker.path[0]) strcat(picker.path,"/");
        strcat(picker.path,name);  // length checked by dest_list
        dest_list();
    } else if (g_hits[PB_Y] && dest_valid) {
        if (!picker.path[0] || !strchr(picker.path+1,'/') || (!strncmp(picker.path,"/mnt/",5) && !strchr(picker.path+5,'/'))) {
            picker.error="Abre una subcarpeta primero"; return;
        }
        strcpy(picker.draft[picker.row],picker.path);
        picker.browsing=0;
    }
}
static void dest_draw(void) {
    const char *labels[]={"Juego (ROM)", "Actualizaciones y DLC", "Extraccion  < / >", "Iniciar descarga"};
    const char *methods[]={"","WFM 7-Zip (requiere helper activo)","Libarchive","Manual: guardar comprimido en /mnt/usb0/ActionMan-temp"};
    ui_rect(0,0,1920,1080,0xCB000000u);
    ui_rect(230,110,1460,860,0xFF11202Bu);
    ui_text(F_H1,300,162,(picker.browsing||picker.editing)?labels[picker.row]:"Guardar en",C_TEXT);
    if (!picker.browsing) {
        if(picker.editing){
            size_t len=strlen(picker.edit);
            const char *tail=picker.edit+(len>54?len-54:0);
            while(*tail && ((unsigned char)*tail&192)==128)tail++;
            ui_text_clip(F_TITLE,300,267,1300,tail,C_GREEN);
            for(int i=0;keys[i];i++){
                int x=307+(i%11)*119,y=365+(i/11)*92;
                char ch[2]={dest_char(i),0};
                ui_rect(x,y,108,80,i==picker.key?0xFF136557u:0xFF1E3445u);
                ui_text(F_TITLE,x+36,y+20,ch[0]==' '?"_ _":ch,C_TEXT);
            }
            ui_text(F_BODY,300,790,"X  Escribir     Cuadrado  Borrar     L1  Mayusculas     R1  Limpiar",C_TEXT2);
            ui_text(F_BODY,300,850,"Triangulo  Aceptar ruta     Circulo  Cancelar",C_TEXT2);
            return;
        }
        for(int i=0;i<4;i++) {
            int y=246+i*150;
            ui_rect(290,y,1340,i==3?88:136,i==picker.row?0xFF136557u:0xFF1E3445u);
            ui_text(F_TITLE,320,y+24,labels[i],C_TEXT);
            if(i==2) ui_text(F_BODY,320,y+78,methods[extract_choice],C_TEXT2);
            if(i<2) ui_text_clip(F_BODY,320,y+78,1260,picker.draft[i],C_TEXT2);
        }
        ui_text(F_BODY,300,876,"Izq / Der  Cambiar     X  Abrir o confirmar     Cuadrado  Escribir     Circulo  Cancelar",C_TEXT2);
        return;
    }
    ui_text_clip(F_BODY,300,240,1300,picker.path[0]?picker.path:"Almacenamiento",C_GREEN);
    int first=picker.index/9*9;
    for(int i=first;i<picker.count && i<first+9;i++){
        int y=300+(i-first)*56;
        if(i==picker.index) ui_rect(290,y,1340,52,0xFF136557u);
        ui_text_clip(F_BODY,318,y+10,1270,picker.names[i],C_TEXT);
    }
    if(picker.error) ui_text(F_SM,300,815,picker.error,C_RED2);
    else if(!picker.count) ui_text(F_SM,300,325,"Sin subcarpetas",C_TEXT2);
    ui_text(F_BODY,300,876,"X  Abrir    Triangulo  Elegir    Cuadrado  Escribir    L1/R1  Pagina    Circulo  Volver",C_TEXT2);
}
