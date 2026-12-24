#pragma once
#include "linux_api.hpp"
#include "model.hpp"

namespace z {
using Action=std::function<void()>;
template<class F> void signal(W widget,const char*name,F fn,W data=nullptr){
    g_signal_connect_data(widget,name,reinterpret_cast<Cb>(+fn),data,nullptr,0);
}
inline void on(W widget,Action action,const char*name="clicked"){
    auto *function=new Action(std::move(action));
    auto exec=+[](W,W p){auto copy=*static_cast<Action*>(p);copy();};
    g_signal_connect_data(widget,name,reinterpret_cast<Cb>(exec),function,
       +[](W p,W){delete static_cast<Action*>(p);},0);
}
inline W css(W w,const string&c,bool add=true){
    if(c.size())(add?gtk_style_context_add_class:gtk_style_context_remove_class)(gtk_widget_get_style_context(w),c.c_str());
    return w;
}
inline W box(bool column=false,int gap=0,const string&c=""){return css(gtk_box_new(column,gap),c);}
inline W pack(W parent,W w,bool expand=false){
    gtk_box_pack_start(parent,w,expand,1,0);return w;
}
inline W space(W parent){return pack(parent,box(),true);}
inline W size(W w,int width,int height){gtk_widget_set_size_request(w,width,height);return w;}
inline W margin(W w,int top,int right,int bottom,int left){
    gtk_widget_set_margin_top(w,top);gtk_widget_set_margin_bottom(w,bottom);
    gtk_widget_set_margin_start(w,left);gtk_widget_set_margin_end(w,right);return w;
}
inline W pad(W w,int x,int y){return margin(w,y,x,y,x);}
inline W tip(W w,const string&s){if(s.size())gtk_widget_set_tooltip_text(w,s.c_str());return w;}
inline W label(const string&s,const string&c="",float align=0.f){
    auto w=css(gtk_label_new(s.c_str()),c);gtk_label_set_xalign(w,align);return w;
}
inline W elide(W w,int limit=1){
    gtk_label_set_ellipsize(w,3);gtk_label_set_max_width_chars(w,limit);return w;
}
inline W text(W w,const string&s){gtk_label_set_text(w,s.c_str());return w;}
inline W checkBox(const string &s,bool v){
    W w=gtk_check_button_new_with_label(s.c_str());gtk_toggle_button_set_active(w,v);return w;
}
inline W field(const string&s,int chars=6,int limit=12){
    W w=gtk_entry_new();
    gtk_entry_set_width_chars(w,chars);gtk_entry_set_max_length(w,limit);
    gtk_entry_set_activates_default(w,1);gtk_entry_set_text(w,s.c_str());return w;
}
inline string readText(W w){return trim(gtk_entry_get_text(w));}
inline W combo(const vector<string>&values,int i){
    W c=gtk_combo_box_text_new();
    for(const auto&v:values)gtk_combo_box_text_append_text(c,v.c_str());
    gtk_combo_box_set_active(c,i);return c;
}
inline W multField(Multiplier value){
    W w=field(editableFactor(value),5,0);
    gtk_entry_set_input_purpose(w,3); // GTK_INPUT_PURPOSE_NUMBER
    gtk_entry_set_placeholder_text(w,isEnglish()?"1.25":"1,25");
    return tip(w,msg::factorHint());
}
inline W column(const string&title,W input){
    auto wrap=box(true,5);pack(wrap,label(title,"input-label"));pack(wrap,input);
    return wrap;
}
inline W even(int gap=10){W w=box(false,gap);gtk_box_set_homogeneous(w,1);return w;}
inline W rule(){return gtk_separator_new(0);}
inline void visible(W w,bool yes){gtk_widget_set_visible(w,yes);}
inline void clearBox(W w){gtk_container_foreach(w,+[](W child,W){gtk_widget_destroy(child);},nullptr);}
inline const array<string,7> ink={"#99530d","#2057b5","#6541b6","#137558","#b63e50","#ae316a","#026e83"};
inline const array<string,7> pale={"#fff0d3","#e5efff","#eee8ff","#dff7ec","#ffe8ec","#fce7f1","#dcf4f8"};
inline bool darkMode=false;
inline const array<string,7> darkInk={"#ffca78","#9ac7ff","#cdb0ff","#75e2c1","#ff96a8","#ffaad1","#8ae4f2"};
inline const array<string,7> darkPale={"#48351f","#233e61","#392d58","#183f39","#4d2738","#49263e","#173846"};
inline const char* tone(const char* light,const char* dark){return darkMode?dark:light;}
inline string iconColor(const string&normal){
    if(!darkMode)return normal;
    for(unsigned i=0;i<ink.size();++i)if(ink[i]==normal)return darkInk[i];
    if(normal=="#364467")return "#c9d6ef";
    if(normal=="#6b7b99"||normal=="#8294ba")return "#a5b7d6";
    return normal;
}
inline const array<string,7> icons={"dawn","sun","moon","bonus","minus","sick","vacation"};
inline const std::map<string,string> paths={
 {"sick","<rect x='2.5' y='6.5' width='19' height='14.5' rx='3'/><path d='M8.5 6V4a1.5 1.5 0 0 1 1.5-1.5h4A1.5 1.5 0 0 1 15.5 4v2M12 10.5v6.5m-3.25-3.25h6.5'/>"},
 {"vacation","<rect x='2' y='6.5' width='20' height='14' rx='3'/><path d='M9 6.5V4a1 1 0 0 1 1-1h4a1 1 0 0 1 1 1v2.5M7 7v13m10-13v13'/>"},
 {"plus","<path d='M5 12h14M12 5v14'/>"},
 {"minus","<circle cx='12' cy='12' r='9'/><path d='M8 12h8'/>"},
 {"prev","<path d='m14.5 6-6 6 6 6'/>"},
 {"next","<path d='m9.5 6 6 6-6 6'/>"},
 {"down","<path d='m6 9 6 6 6-6'/>"},
 {"dawn","<path d='M2 17h20M6 21h12M6 17a6 6 0 0 1 12 0M12 8V3m-3 3 3-3 3 3M3 10l2 2m16-2-2 2'/>"},
 {"sun","<circle cx='12' cy='12' r='4.4'/><path d='M12 1v3m0 16v3M1 12h3m16 0h3M4.2 4.2l2 2m11.6 11.6 2 2m0-15.6-2 2M6.2 17.8l-2 2'/>"},
 {"moon","<path d='M20.5 14.5A9 9 0 0 1 9.5 3.4a9 9 0 1 0 11 11.1Z'/><path d='M17 3v6m-3-3h6'/>"},
 {"bonus","<rect x='3' y='8' width='18' height='4' rx='1'/><path d='M5 12v9h14v-9M12 8v13M12 8C1 8 6 0 9 4zM12 8c11 0 6-8 3-4z'/>"},
 {"rotate","<path d='M4 10a8 8 0 0 1 14-4l2 2M20 3v5h-5M20 14a8 8 0 0 1-14 4l-2-2M4 21v-5h5'/>"},
 {"export","<path d='M12 3v12m-5-5 5 5 5-5M4 15v4a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2v-4'/>"},
 {"settings","<path d='M9.6 2h4.8l.6 2.8 2.2 1.3 2.7-.8 2.3 4.1-2.1 2v1.7l2.1 1.8-2.3 4-2.7-.8-2.2 1.2-.6 2.7H9.6L9 19.3l-2.2-1.2-2.7.8-2.3-4 2.1-1.8v-1.9l-2.1-1.8 2.3-4.1 2.7.8L9 4.8z'/><circle cx='12' cy='12' r='3.2'/>"},
 {"pen","<path d='m4 16 12-12a2 2 0 0 1 3 0l1 1a2 2 0 0 1 0 3L8 20l-5 1zM14 6l4 4'/>"},
 {"undo","<path d='M3 9h11a6 6 0 0 1 0 12h-2M8 4 3 9l5 5'/>"},
 {"check","<path d='m5 12 4 4 10-10'/>"},
 {"calendar","<rect x='3' y='5' width='18' height='16' rx='3'/><path d='M7 3v4m10-4v4M3 10h18M8 14h2m4 0h2m-8 3h2'/>"},
 {"empty","<rect x='3' y='5' width='18' height='16' rx='3'/><path d='M7 3v4m10-4v4M3 10h18M10 15h4m-2-2v4'/>"},
 {"logo","<rect width='24' height='24' rx='6' fill='#345be9' stroke='none'/><rect x='4.5' y='6' width='14.5' height='13' rx='2.5' stroke='white' stroke-width='1.5'/><path d='M8.2 4v4m7-4v4M5 10h13' stroke='white' stroke-width='1.5'/><circle cx='16.8' cy='16.8' r='5.25' fill='#91f3d9' stroke='#345be9' stroke-width='1.25'/><path d='M16.8 14.4v2.5l1.6 1' stroke='#183b89' stroke-width='1.35'/>"}
};
inline W bitmap(const string&name,int n,const string&color="#364467"){
    auto xml="<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24' width='"+to_string(n)+"' height='"+to_string(n)+"'><g stroke='"+color+"' stroke-width='1.9' stroke-linecap='round' stroke-linejoin='round' fill='none'>"+paths.at(name)+"</g></svg>";
    auto loader=gdk_pixbuf_loader_new_with_type("svg",nullptr);
    if(!loader)return nullptr;
    gdk_pixbuf_loader_write(loader,reinterpret_cast<const unsigned char*>(xml.data()),xml.size(),nullptr);
    gdk_pixbuf_loader_close(loader,nullptr);
    auto pix=gdk_pixbuf_loader_get_pixbuf(loader);if(pix)g_object_ref(pix);
    g_object_unref(loader);return pix;
}
struct Symbol {string name;int size;string color;};
inline std::map<W,Symbol> liveSymbols;
inline void repaintIcons(){
    for(const auto &[widget,s]:liveSymbols){
        if(auto pix=bitmap(s.name,s.size,iconColor(s.color))){
            gtk_image_set_from_pixbuf(widget,pix);g_object_unref(pix);
        }
    }
}
inline W icon(const string&name,int n=18,const string&color="#364467"){
    auto pix=bitmap(name,n,iconColor(color));
    if(!pix)return label(name=="next"?"›":name=="prev"?"‹":name=="settings"?"⚙":name=="export"?"↓":name=="undo"?"↶":"•");
    auto w=gtk_image_new_from_pixbuf(pix);
    liveSymbols.emplace(w,Symbol{name,n,color});
    signal(w,"destroy",[](W widget,W){liveSymbols.erase(widget);});
    g_object_unref(pix);return w;
}
inline W button(const string&title,const string&symbol="",const string&style="",const string&help="",const string&color="#364467",int n=18){
    W w=css(gtk_button_new(),style);
    if(!symbol.empty()){
        W row=box(false,7);gtk_widget_set_halign(row,3);
        pack(row,icon(symbol,n,color));
        if(title.size())pack(row,label(title));
        gtk_container_add(w,row);
    }else gtk_button_set_label(w,title.c_str());
    if(!title.size())css(w,"square");
    return tip(w,help);
}
inline W action(W parent,const string&title,const string&symbol,const string&style,const string&help,Action fn,bool expand=false){
    W w=button(title,symbol,style,help,style=="primary"?"#ffffff":"#364467");pack(parent,w,expand);on(w,fn);return w;
}
}

