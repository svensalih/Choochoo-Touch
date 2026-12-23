package com.paiheulevrai.choochootracker;

import android.app.AlertDialog;
import android.content.SharedPreferences;
import android.widget.EditText;
import android.widget.Toast;
import java.io.File;
import java.util.ArrayList;
import org.json.JSONArray;

// Dialogs only. SDL owns the current song, edits and filesystem writes.
final class StorageMenu {
    private final ChooChooTrackerActivity host;
    private final SharedPreferences prefs;
    private final String key;
    private final ArrayList<String> recent = new ArrayList<>();

    StorageMenu(ChooChooTrackerActivity activity) {
        host = activity;
        prefs = host.getSharedPreferences("projectHistory",0);
        key = host.getWorkspacePath();
        try {
            JSONArray a = new JSONArray(prefs.getString(key,"[]"));
            for (int i=0;i<a.length();i++) recent.add(a.getString(i));
        } catch (org.json.JSONException ignored) {}
    }

    private AlertDialog.Builder dialog(String title) {
        return new AlertDialog.Builder(host,android.R.style.Theme_Material_Dialog_Alert)
            .setTitle(title).setNegativeButton("Cancel",null);
    }

    void show(int kind,String name) {
        if (kind==0) {
            if (name.endsWith(".bak.cct")) return;
            recent.remove(name);
            recent.add(0,name);
            while (recent.size()>8) recent.remove(8);
            prefs.edit().putString(key,new JSONArray(recent).toString()).apply();
        } else if (kind==14) {
            dialog("Missing audio").setMessage("Save " + name + " as a separate copy with missing audio? "
                + "The original stays open. Autosave is paused until you replace the missing sounds.")
                .setPositiveButton("Save copy",(d,i) -> send(14,name)).show();
        } else if (kind==5) {
            openRecent(false);
        } else if (kind==6) {
            enterName(2,name);
        } else if (kind==7) {
            openRecent(true);
        } else if (kind>=9 && kind<=13) {
            enterName(kind,name);
        } else if (kind==4) {
            dialog(name.isEmpty()?"Sample":name).setItems(
                new String[]{"Save full WAV locally","Rename instrument","Export full WAV","Export trimmed WAV"},
                (d,i) -> enterName(i+5,name)).show();
        } else {
            String[] options = kind==3 ? new String[]{"Save","Save As","Recent","Restore previous save"}
                                       : new String[]{"Save","Save As","Recent"};
            dialog(name.isEmpty()?"Untitled":name).setItems(options,(d,i) -> {
                if (i==2) openRecent(true);
                else if (i==3) confirm(4,"Previous save","");
                else if (i==0 && kind!=1) send(1,"");
                else enterName(2,name);
            }).show();
        }
    }

    private void openRecent(boolean active) {
        if (recent.isEmpty()) {
            Toast.makeText(host,"No recent projects",Toast.LENGTH_SHORT).show();
            return;
        }
        String[] names = new String[recent.size()];
        for (int i=0;i<names.length;i++) names[i]=new File(recent.get(i)).getName();
        dialog("Recent projects").setItems(names,(d,i) -> {
            if (active) confirm(3,names[i],recent.get(i));
            else send(3,recent.get(i));
        }).show();
    }

    private void confirm(int action,String label,String path) {
        dialog(label).setMessage("Close this project and discard unsaved changes?")
            .setPositiveButton("Open",(d,i) -> send(action,path)).show();
    }

    private void enterName(int action,String current) {
        EditText field = new EditText(host);
        field.setSingleLine(true);
        field.setTextColor(0xffffd28b);
        boolean number=action==11 || action==12;
        boolean label=action==9 || action==10 || action==13;
        if (number) field.setInputType(android.text.InputType.TYPE_CLASS_NUMBER);
        field.setText(current);
        field.selectAll();
        String title = action==2?"Project name":action==6?"Instrument name":action==8?"Trimmed WAV name":"Full WAV name";
        if (label) title=action==13?"Track name":action==9?"Chain name":"Phrase name";
        if (action==13) field.setHint("Empty = auto");
        int highest=action==11?254:1023;
        if (number) title=(action==11?"Chain":"Phrase")+" number (0–"+highest+")";
        AlertDialog prompt = dialog(title).setView(field).setPositiveButton("OK",null).show();
        prompt.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener(v -> {
            String name=field.getText().toString().trim();
            int max=action==6 || label ?15:24;
            if (number) {
                if (!name.matches("[0-9]{1,4}") || Integer.parseInt(name)>highest) {
                    field.setError("Enter 0–"+highest);
                    return;
                }
            } else if (name.length()>max || !(label && name.isEmpty()) && !name.matches("[a-zA-Z0-9 _-]+")) {
                field.setError("1–"+max+" characters · A–Z, a–z, 0–9, space, _ or -");
                return;
            }
            send(action,name);
            prompt.dismiss();
        });
    }

    private void send(int action,String value) {
        ChooChooTrackerActivity.storageChoice(action,value);
    }
}
