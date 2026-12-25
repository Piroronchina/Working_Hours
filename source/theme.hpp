#pragma once
#include "ui.hpp"
namespace z {
inline void applyTheme(bool dark){
darkMode=dark;
g_object_set(gtk_settings_get_default(),"gtk-application-prefer-dark-theme",int(dark),nullptr);
const char* style=R"css(
window.zminy, dialog.zminy {
    background: #f5f7fb;
    color: #172443;
    font: 14px "Noto Sans", "DejaVu Sans", sans-serif;
}
.zminy .header {background:#fff; border-bottom:1px solid #e1e6f0; padding: 12px 22px;}
.zminy label {color:inherit; text-shadow:none;}
.zminy button, .zminy entry {
    background:#fff; background-image:none; color: #2f3c5a; border: 1px solid #dce2ed;
    border-radius: 9px; padding: 0 12px; min-height:36px;
    min-width: 0; box-shadow:none; text-shadow:none; font-size:14px; font-weight:600;
    outline-offset:-3px; outline-color:#6188ff;
}
.zminy button:hover {background:#f1f5ff; border-color:#c3d1fa;color:#294bbc;}
.zminy button:active, .zminy button:checked{background:#e8eeff;color:#244dd4;border-color:#94adf7;}
.zminy button:disabled{opacity:0.45;}
.zminy button.square {min-width:36px; padding:0;}
.zminy button.tiny {min-width:29px;min-height:29px;padding:0 2px;}
.zminy button.flatbtn {border-color:transparent;background:transparent;}
.zminy button.flatbtn:hover {background:#ebf0fb;}
.zminy button.primary{background:#345be9;border-color:#345be9;color:white;font-weight:700;padding:0 16px;}
.zminy button.primary:hover{background:#2449ce;border-color:#2449ce;}
.zminy button.primary:active{background:#173ba8;}
.zminy button.link{color:#3157d9; background:#ecf1ff; border-color:transparent;font-size:13px;}
.zminy button.link:hover{background:#dce7ff;}
.zminy button.remove{background:#fff3f4;color:#b42842;border-color:#f7d8df;}
.zminy button.remove:hover{background:#ffdfe4;}
.zminy button.month{background:transparent; color:#152240; border:0;font-size:23px;font-weight:800;padding:0 5px;}
.zminy button.month:hover{color:#3055cf;}
.zminy button.undo{background:transparent; border-color:transparent; color:#506084; font-size:13px;padding:0 6px;}
.zminy button.undo:hover{background:#e7edf9;}
.zminy .brand{font-size:21px;font-weight:800;letter-spacing:-0.6px;color:#192843;}
.zminy .panel{border:1px solid #e1e6f0;border-radius:16px;background:white;}
.zminy .section{font-size:18px;font-weight:800;color:#1b2b4a;}
.zminy .subtitle{font-size:14px;font-weight:600;color:#25375a;}
.zminy .subtle{font-size:13px;font-weight:400;color:#64738d;}
.zminy .small{font-size:12px;font-weight:500;color:#687894;}
.zminy .positive{color:#137960;font-weight:700;font-size:14px;}
.zminy .danger{color:#b6364a;font-size:13px;font-weight:600;}
.zminy .badge {font-size:12px;font-weight:600; color:#3255ca; background:#e9efff; border-radius:6px; padding:3px 7px;}
.zminy .dayrow{padding:8px 8px; border:1px solid #e2e8f1;background:#fbfcff;border-radius:10px;}
.zminy .dayrow:hover{background:#f2f6ff; border-color:#aabff5;}
.zminy .dayrow .subtle{font-size:12px;}
.zminy .dayrow .ot-detail{font-size:12px;font-weight:600;color:#2856b9;}
.zminy .dayrow .subtitle {font-size:14px;}
.zminy .empty {color:#73829a;font-size:13px;}
.zminy .tag0 {background:#fff0d3; color:#99530d;}
.zminy .tag1 {background:#e5efff; color:#2057b5;}
.zminy .tag2 {background:#eee8ff; color:#6541b6;}
.zminy .tag3 {background:#dff7ec; color:#137558;}
.zminy .tag4 {background:#ffe8ec; color:#b63e50;}
.zminy .tag5 {background:#fce7f1; color:#ae316a;}
.zminy .tag6 {background:#dcf4f8; color:#026e83;}
.zminy button.quick.leave {min-height:36px;font-size:13px;font-weight:600;}
.zminy .tag {border-radius:8px; padding: 7px;}
.zminy button.quick {border-color:transparent; min-height:42px;padding:0 4px; font-size:14px;font-weight:700;}
.zminy button.quick:hover{border-color:currentColor;}
.zminy button.quick.with-minutes {font-size:12px;padding:0 2px;}
.zminy entry.preset-time {font-size:14px;padding:0 8px;min-height:36px;}
.zminy entry.preset-error, .zminy entry.preset-error:focus {border-color:#e05b75;}
.zminy #rate {font-size:13px;font-weight:600;color:#355cd3;}
.zminy button.soft {min-height:34px;background:#fff; color:#246c5b; border-color:#d3e6e2; font-size:13px;}
.zminy button.soft:hover {background:#ebfaf5;}
.zminy entry {font-size:15px; font-weight:500;padding:0 10px; min-height:38px;caret-color:#264dcc;}
.zminy entry:focus{border-color:#5074e9;box-shadow:0 0 0 2px #e0e9ff;}
.zminy entry selection {background:#345be9; color:white;}
.zminy combobox button {padding: 0 9px;min-height:38px; font-size:14px;}
.zminy separator {background:#e4e9f2;min-height:1px; min-width:1px;}
.zminy .input-label{font-size:13px;font-weight:600;color:#556684;}
.zminy .sum {background:#eaf1ff; padding:12px 14px;color:#254dbb;font-weight:700;font-size:15px; border-radius:10px;}
.zminy .form {background:#fff; padding:20px; border-radius:12px; border:1px solid #e1e6ef;}
.zminy .formtitle{font-size:21px;font-weight:800;color:#172444;}
.zminy checkbutton {color:#394967; font-size:14px;}
.zminy checkbutton:disabled {opacity:0.55;}
.zminy checkbutton check {background:white; border:1px solid #aebbd2; min-width:17px;min-height:17px;border-radius:5px;margin-right:5px;}
.zminy checkbutton check:checked {background:#345be9;color:white; border-color:#345be9;}
.zminy scrolledwindow, .zminy viewport {background:transparent;border:none;box-shadow:none;}
.zminy scrollbar, .zminy scrollbar trough {background:transparent;border:none;box-shadow:none;}
.zminy scrollbar.vertical slider {background:#bac7df;min-width:6px;min-height:26px;margin:2px 3px;border:0;border-radius:6px;}
.zminy scrollbar.vertical slider:hover {background:#839dd1;}
.zminy .actions{padding:0 14px 14px 14px;}
.zminy .tabs {background:#f1f4f9; padding:3px; border-radius:11px;}
.zminy .tabs button {font-size:13px;font-weight:600;min-height:31px;border:1px solid transparent; background:transparent; color:#61708b; padding:0 11px; border-radius:8px;}
.zminy .tabs button:hover {background:#e2e9fa; color:#284dbd;}
.zminy .tabs button.selected {background:#ffffff; color:#2c53d7; border-color:#dee5f1; box-shadow:0 1px 2px rgba(8,29,79,.06);}
.zminy button.toggle-theme {border-color:transparent;}
.zminy button.toggle-theme:hover {background:#e8efff;}
.zminy .helper {font-size:12px;color:#637290;}
.zminy button.currency-row {min-height:40px;padding:1px 9px;border-color:transparent;}
.zminy .currency-symbol {background:#eaf1ff;color:#2952bd;font-size:15px;font-weight:700;border-radius:7px;}
.zminy button.locked:disabled {opacity:0.93;}
)css";
const char* night=R"css(
window.zminy, dialog.zminy {background:#0e141f; color:#dce6fa;}
.zminy .header {background:#151d2b; border-color:#293449;}
.zminy button, .zminy entry {background:#1b2637; border-color:#344158; color:#d2dff4; outline-color:#95b3ff;}
.zminy button:hover {background:#263754; color:#c6daff; border-color:#546e99;}
.zminy button:active, .zminy button:checked {background:#273e64; color:#bcd3ff;border-color:#7899ef;}
.zminy button.flatbtn, .zminy button.month, .zminy button.undo, .zminy button.toggle-theme {background:transparent; border-color:transparent;}
.zminy button.flatbtn:hover, .zminy button.undo:hover, .zminy button.toggle-theme:hover {background:#243350;}
.zminy button.primary{background:#355fda; border-color:#466ee5; color:#fff;}
.zminy button.primary:hover{background:#426ce7;border-color:#6289ff;}
.zminy button.primary:active{background:#3051c0;}
.zminy button.link{background:#1b2c4a; color:#abc6ff; border-color:#273d65;}
.zminy button.link:hover{background:#2b4267;}
.zminy button.remove{background:#3e2331; color:#ffa1ac; border-color:#69303e;}
.zminy button.remove:hover{background:#5c2b41;}
.zminy button.month, .zminy .formtitle, .zminy .brand, .zminy .section {color:#ebf1ff;}
.zminy button.month:hover, .zminy #rate {color:#97b9ff;}
.zminy button.undo, .zminy .input-label, .zminy checkbutton {color:#b4c3df;}
.zminy .panel, .zminy .form {background:#161e2b; border-color:#2b374b;}
.zminy .subtitle {color:#dbe5f9;}
.zminy .subtle, .zminy .small, .zminy .empty, .zminy .helper {color:#a7b6d0;}
.zminy .positive {color:#75e2c1;}
.zminy .danger {color:#ff93a3;}
.zminy .badge {color:#b1ccff; background:#1e3255;}
.zminy .dayrow .ot-detail{color:#a7c7ff;}
.zminy .dayrow{background:#1a2536; border-color:#314055;}
.zminy .dayrow:hover{background:#22334e; border-color:#5574a9;}
.zminy .tag0 {background:#48351f; color:#ffca78;}
.zminy .tag1 {background:#233e61; color:#9ac7ff;}
.zminy .tag2 {background:#392d58; color:#cdb0ff;}
.zminy .tag3 {background:#183f39; color:#75e2c1;}
.zminy .tag4 {background:#4d2738; color:#ff96a8;}
.zminy .tag5 {background:#49263e; color:#ffaad1;}
.zminy .tag6 {background:#173846; color:#8ae4f2;}
.zminy button.quick:hover{color:#eff5ff; background:#29384f;}
.zminy button.soft {background:#172d2e; color:#7de0be; border-color:#285049;}
.zminy button.soft:hover {background:#1e443d;}
.zminy separator {background:#303e53;}
.zminy .sum {background:#1e3255; color:#b1ccff;}
.zminy entry {background:#111926; color:#e4edff; caret-color:#aac7ff;}
.zminy entry:focus {border-color:#6e97fc; box-shadow:0 0 0 2px #203764;}
.zminy entry selection {background:#385edb; color:#fff;}
.zminy checkbutton check {background:#111926; border-color:#5a6c89;}
.zminy checkbutton check:checked {background:#4165dc; color:#fff; border-color:#567ff6;}
.zminy .tabs {background:#0e1520;}
.zminy .tabs button {background:transparent; color:#aab8d2;}
.zminy .tabs button:hover {background:#1e2d45; color:#d0def8;}
.zminy .tabs button.selected {background:#273c60; color:#c7dcff; border-color:#3a5480; box-shadow:none;}
.zminy button.currency-row {background:#161e2b; border-color:transparent;}
.zminy button.currency-row:hover {background:#263754;}
.zminy .currency-symbol {background:#243757; color:#bcd5ff;}
.zminy scrollbar.vertical slider {background:#485f84;}
.zminy scrollbar.vertical slider:hover {background:#7392c5;}
menu, menuitem, tooltip, tooltip.background {background:#1b2535; color:#dfe9ff;}
menuitem:hover {background:#2c436b; color:#fff;}
menuitem label, tooltip label {color:inherit; text-shadow:none;}
messagedialog, messagedialog .dialog-action-area {background:#151e2b; color:#e4edff;}
messagedialog label {color:#e4edff;}
messagedialog button {background:#253653; color:#e1ebff; box-shadow:none; text-shadow:none; border-color:#415378;}
messagedialog button:hover {background:#345494;}
.zsave, .zsave headerbar, .zsave filechooser, .zsave .dialog-action-area, .zsave .path-bar, .zsave actionbar, .zsave paned, .zsave .background, .zsave box, .zsave .sidebar, .zsave scrolledwindow, .zsave placesview {
    background:#151e2b; color:#d5e0f6; border-color:#303c55; text-shadow:none;
}
.zsave treeview.view, .zsave .view, .zsave list, .zsave viewport, .zsave row, .zsave .sidebar row, .zsave entry {
    background:#111926; color:#dce7fa; border-color:#344158; caret-color:#adc9ff;
}
.zsave label, .zsave image, .zsave button box, .zsave row box {background:transparent; color:inherit; text-shadow:none; -gtk-icon-shadow:none;}
.zsave button, .zsave treeview header button {
    background:#1e2c42; color:#c5d6ef; border-color:#354259; box-shadow:none; text-shadow:none;
}
.zsave button:hover, .zsave .sidebar row:hover, .zsave .view:hover, .zsave treeview header button:hover {background:#243853; color:#e0eaff;}
.zsave treeview.view:selected, .zsave .sidebar row:selected, .zsave entry selection, .zsave button:checked, .zsave button.suggested-action {background:#3456bf; color:#fff;}
.zsave separator, .zsave paned separator, .zsave scrollbar, .zsave scrollbar trough {background:#2c3649; border-color:#2c3649;}
)css";
    static W provider=nullptr;
    if(!provider){
        provider=gtk_css_provider_new();
        gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),provider,650);
        if(auto logo=bitmap("logo",96)){gtk_window_set_default_icon(logo);g_object_unref(logo);}
    }
    string rules=style;
    if(dark)rules+=night;
    GErrorDetails*err=nullptr;
    if(!gtk_css_provider_load_from_data(provider,rules.c_str(),-1,&err)&&err){
        std::fprintf(stderr,"CSS: %s\n",err->message);g_error_free(err);
    }
    repaintIcons();
}
}

