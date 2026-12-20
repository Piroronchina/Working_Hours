#include "app.hpp"
#include "pages.hpp"
#include "dialogs.hpp"
int main(int argc,char**argv){
    umask(0077);
    g_set_prgname("working-hours");
    g_set_application_name(z::appName);
    if(!gtk_init_check(&argc,&argv)){
        std::fputs("Working Hours requires a Linux desktop session.\nВідкрий програму в графічному режимі Linux.\n",stderr);return 1;
    }
    try{
        z::App app;
        app.start();
        return 0;
    }catch(const std::exception&e){
        z::notice(nullptr,e.what());
        return 1;
    }
}
