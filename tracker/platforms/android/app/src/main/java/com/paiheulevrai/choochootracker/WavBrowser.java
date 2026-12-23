package com.paiheulevrai.choochootracker;

import android.app.Dialog;
import android.content.*;
import android.database.Cursor;
import android.media.MediaPlayer;
import android.net.Uri;
import android.os.SystemClock;
import android.provider.DocumentsContract;
import android.provider.DocumentsContract.Document;
import android.view.*;
import android.widget.*;
import java.util.*;
import java.util.concurrent.*;
import org.json.JSONArray;

// Read-only SAF browser. Only the second tap hands a file to the existing importer.
final class WavBrowser extends Dialog {
    static final int FOLDER = 4110, FILE = 4111;
    private static final String HINT = "Tap to listen  ·  Double tap to load";
    private final ChooChooTrackerActivity host;
    private final SharedPreferences prefs;
    private final ExecutorService worker = Executors.newSingleThreadExecutor();
    private final TextView title, status;
    private final ListView list;
    private final ArrayList<Entry> path = new ArrayList<>();
    private final ArrayList<Entry> favorites, recent;
    private MediaPlayer player;
    private final WavTap taps = new WavTap();
    private volatile int generation;

    private static class Entry {
        final Uri uri;
        final String name;
        final boolean folder;
        String localFolder;
        Entry(Uri uri, String name, boolean folder) {
            this.uri = uri;
            this.name = name;
            this.folder = folder;
        }
        public String toString() { return (folder ? "▸  " : "") + name; }
    }

    WavBrowser(ChooChooTrackerActivity activity) {
        super(activity, android.R.style.Theme_Material_NoActionBar);
        host = activity;
        prefs = host.getSharedPreferences("wavLibrary", Context.MODE_PRIVATE);
        favorites = read("folders");
        recent = read("recent");
        LinearLayout panel = new LinearLayout(host);
        panel.setFitsSystemWindows(true);
        panel.setOrientation(LinearLayout.VERTICAL);
        panel.setBackgroundColor(0xff15110b);
        LinearLayout nav = new LinearLayout(host);
        panel.addView(nav);
        for (String label : new String[]{"‹ Back", "Favorites", "Recent", "File"}) {
            TextView view = row(label);
            nav.addView(view, new LinearLayout.LayoutParams(0,-2,1));
            view.setGravity(Gravity.CENTER);
            view.setOnClickListener(v -> {
                switch (label) {
                    case "‹ Back": onBackPressed(); break;
                    case "Favorites": home(); break;
                    case "Recent": path.clear(); showRows("Recent imports", recent); break;
                    case "File": pick(FILE); break;
                }
            });
        }
        TextView recordings = row("Recordings / Stems");
        recordings.setOnClickListener(v -> recordings());
        LinearLayout sources=new LinearLayout(host);
        sources.addView(recordings,new LinearLayout.LayoutParams(0,-2,1));
        TextView video=row("Screen recordings");
        video.setOnClickListener(v -> {
            ++generation;
            stop();
            Intent intent=new Intent(Intent.ACTION_OPEN_DOCUMENT).setType("video/*")
                .addCategory(Intent.CATEGORY_OPENABLE);
            host.startActivityForResult(intent,FILE);
        });
        sources.addView(video,new LinearLayout.LayoutParams(0,-2,1));
        panel.addView(sources);
        panel.addView(title = row(""));
        title.setBackgroundColor(0xff30251a);
        panel.addView(list = new ListView(host), new LinearLayout.LayoutParams(-1,0,1));
        panel.addView(status = row(HINT));
        status.setOnClickListener(v -> { ++generation; stop(); });
        setContentView(panel);
        if (favorites.isEmpty()) home();
        else open(favorites.get(0));
    }

    private TextView row(String text) {
        TextView v = new TextView(host);
        int dp = Math.round(8 * host.getResources().getDisplayMetrics().density);
        v.setPadding(dp,dp,dp,dp);
        v.setMinHeight(6*dp);
        v.setGravity(Gravity.CENTER_VERTICAL);
        v.setTextColor(0xffffd28b);
        v.setTextSize(17);
        v.setText(text);
        return v;
    }

    private ArrayList<Entry> read(String key) {
        ArrayList<Entry> entries = new ArrayList<>();
        try {
            JSONArray a = new JSONArray(prefs.getString(key,"[]"));
            for (int i=0; i<a.length(); i+=2)
                entries.add(new Entry(Uri.parse(a.getString(i)),a.getString(i+1),key.equals("folders")));
        } catch (org.json.JSONException ignored) {}
        return entries;
    }

    private void save(String key, List<Entry> entries) {
        JSONArray a = new JSONArray();
        for (Entry e : entries) a.put(e.uri.toString()).put(e.name);
        prefs.edit().putString(key,a.toString()).apply();
    }

    private void recordings() {
        path.clear();
        showRows("Recordings / Stems",Collections.emptyList());
        int request = generation;
        worker.execute(() -> {
            List<Entry> rows = new ArrayList<>();
            for (String folder : new String[]{"Recordings","Stems"}) {
                Map<String,Uri> files = new TreeMap<>(Collections.reverseOrder());
                host.listSamples(files,folder);
                for (String name : files.keySet()) {
                    if (!isWav(name) || name.contains("/") || name.getBytes(java.nio.charset.StandardCharsets.UTF_8).length>115) continue;
                    Entry entry = new Entry(files.get(name),name,false);
                    entry.localFolder = folder;
                    rows.add(entry);
                }
            }
            host.runOnUiThread(() -> {
                if (generation==request) showRows("Recordings / Stems",rows);
            });
        });
    }

    private void home() {
        path.clear();
        ArrayList<Entry> rows = new ArrayList<>(favorites);
        rows.add(0,new Entry(null,"Add folder",true));
        showRows("Favorite folders",rows);
        status.setText("Hold a favorite to remove it");
        list.setOnItemLongClickListener((parent,v,index,id) -> {
            if (index > 0) {
                favorites.remove(index-1);
                save("folders",favorites);
                home();
            }
            return true;
        });
    }

    private void pick(int code) {
        ++generation;
        stop();
        Intent intent = new Intent(code == FILE ? Intent.ACTION_OPEN_DOCUMENT : Intent.ACTION_OPEN_DOCUMENT_TREE);
        if (code == FILE) intent.setType("*/*").addCategory(Intent.CATEGORY_OPENABLE);
        host.startActivityForResult(intent,code);
    }

    void picked(int code, Uri uri) {
        boolean folder = code == FOLDER;
        try {
            host.getContentResolver().takePersistableUriPermission(uri,Intent.FLAG_GRANT_READ_URI_PERMISSION);
        } catch (SecurityException ignored) {
            Toast.makeText(host,"Access may expire after restart",Toast.LENGTH_SHORT).show();
        }
        path.clear();
        Uri doc = folder ? DocumentsContract.buildDocumentUriUsingTree(uri,DocumentsContract.getTreeDocumentId(uri)) : uri;
        int request = ++generation;
        worker.execute(() -> {
            try (Cursor c = host.getContentResolver().query(doc,new String[]{Document.COLUMN_DISPLAY_NAME},null,null,null)) {
                if (c == null || !c.moveToFirst() || c.isNull(0)) throw new IllegalStateException();
                Entry e = new Entry(doc,c.getString(0),folder);
                host.runOnUiThread(() -> {
                    if (generation != request) return;
                    if (folder) {
                        favorites.removeIf(f -> f.uri.equals(doc));
                        favorites.add(0,e);
                        save("folders",favorites);
                        open(e);
                    } else if (isMedia(e.name)) showRows("Selected file",Collections.singletonList(e));
                    else status.setText("Choose audio or video");
                });
            } catch (Exception ex) { failed(request); }
        });
    }

    private void failed(int request) {
        host.runOnUiThread(() -> {
            if (request == generation) status.setText("Unavailable · Choose again via Favorites or File");
        });
    }

    private static boolean isMedia(String name) {
        String lower=name.toLowerCase(Locale.ROOT);
        for (String ext:new String[]{".wav",".mp4",".webm",".mkv",".mov",".3gp",".m4a",".aac",".mp3",".ogg",".flac"})
            if (lower.endsWith(ext)) return true;
        return false;
    }

    private void importAudio(Entry e) {
        final int request=++generation;
        final boolean wav=isWav(e.name);
        status.setText(wav ? "Loading WAV… Tap to cancel":"Extracting audio… Tap to cancel");
        worker.execute(() -> {
            java.io.File tmp=null;
            String stem=e.name.substring(0,Math.min(42,e.name.lastIndexOf('.'))).replaceAll("[^A-Za-z0-9._ -]","_");
            String name=stem+"-"+UUID.randomUUID().toString().substring(0,12)+".wav";
            java.util.function.BooleanSupplier cancelled=()->request!=generation || Thread.currentThread().isInterrupted();
            boolean created=false, complete=false;
            try {
                if (cancelled.getAsBoolean()) return;
                if (!wav) {
                    tmp=java.io.File.createTempFile("ambr-", ".wav",host.getCacheDir());
                    AudioExtract.decode(host,e.uri,tmp,cancelled);
                }
                if (cancelled.getAsBoolean()) return;
                try (java.io.InputStream in=wav ? host.getContentResolver().openInputStream(e.uri)
                                                : new java.io.FileInputStream(tmp);
                     java.io.OutputStream out=host.createWorkspaceFile("samples",name)) {
                    created=true;
                    AudioImport.copy(in,out,cancelled);
                }
                if (cancelled.getAsBoolean()) return;
                complete=true;
                host.runOnUiThread(()->{
                    if (generation!=request || !isShowing()) return;
                    ChooChooTrackerActivity.sampleReady(name);
                    remember(e);
                });
            } catch (Exception ex) {
                host.runOnUiThread(()->{
                    if (generation==request) status.setText(wav ? "Check file access and free space"
                        : "Check audio track, format or size (64 MB decoded)");
                });
            } finally {
                if (tmp!=null) tmp.delete();
                if (created && !complete) host.discardPartialImport(name);
            }
        });
    }

    private void remember(Entry e) {
        recent.removeIf(f -> f.uri.equals(e.uri));
        recent.add(0,e);
        if (recent.size()>24) recent.remove(24);
        save("recent",recent);
        dismiss();
    }

    private static boolean isWav(String name) {
        return name.toLowerCase(Locale.ROOT).endsWith(".wav");
    }

    private void open(Entry folder) {
        path.add(folder);
        showRows(folder.name,Collections.emptyList());
        status.setText("Loading…");
        int request = generation;
        worker.execute(() -> {
            Uri children = DocumentsContract.buildChildDocumentsUriUsingTree(folder.uri,DocumentsContract.getDocumentId(folder.uri));
            String[] columns = {Document.COLUMN_DOCUMENT_ID,Document.COLUMN_DISPLAY_NAME,Document.COLUMN_MIME_TYPE};
            try (Cursor c = host.getContentResolver().query(children,columns,null,null,null)) {
                ArrayList<Entry> rows = new ArrayList<>();
                if (c == null) throw new IllegalStateException();
                while (c.moveToNext()) {
                    boolean dir = Document.MIME_TYPE_DIR.equals(c.getString(2));
                    String name = c.getString(1);
                    if (name != null && (dir || isMedia(name)))
                        rows.add(new Entry(DocumentsContract.buildDocumentUriUsingTree(folder.uri,c.getString(0)),name,dir));
                }
                rows.sort(Comparator.comparing((Entry e) -> !e.folder).thenComparing(e -> e.name,String.CASE_INSENSITIVE_ORDER));
                host.runOnUiThread(() -> {
                    if (request == generation) showRows(folder.name,rows);
                });
            } catch (Exception ex) { failed(request); }
        });
    }

    private void showRows(String label,List<Entry> entries) {
        ++generation;
        stop();
        title.setText(label);
        if (entries.isEmpty()) status.setText("No audio or video files");
        list.setOnItemLongClickListener(null);
        list.setAdapter(new ArrayAdapter<Entry>(host,android.R.layout.simple_list_item_1,entries) {
            @Override public View getView(int index, View recycled, ViewGroup parent) {
                TextView v = recycled == null ? row("") : (TextView)recycled;
                v.setText(getItem(index).toString());
                return v;
            }
        });
        list.setOnItemClickListener((parent,v,index,id) -> {
            Entry e = entries.get(index);
            if (e.uri == null) pick(FOLDER);
            else if (e.folder) open(e);
            else tap(e);
        });
    }

    private void tap(Entry e) {
        ++generation;
        long now = SystemClock.uptimeMillis();
        boolean load = taps.select(e,now,ViewConfiguration.getDoubleTapTimeout());
        release();
        if (load) {
            if (e.localFolder != null) {
                ChooChooTrackerActivity.sampleReady(e.localFolder+"/"+e.name);
                dismiss();
            } else importAudio(e);
            return;
        }
        status.setText("■  " + e.name);
        MediaPlayer p = player = new MediaPlayer();
        p.setOnPreparedListener(mp -> { if (mp == player) mp.start(); });
        p.setOnCompletionListener(mp -> { if (mp == player) release(); });
        p.setOnErrorListener((mp,what,extra) -> { previewFailed(mp); return true; });
        try {
            p.setDataSource(host,e.uri);
            p.prepareAsync();
        } catch (Exception ex) { previewFailed(p); }
    }

    private void previewFailed(MediaPlayer p) {
        if (p != player) return;
        release();
        status.setText("Preview unavailable · Double tap to load");
    }

    private void release() {
        if (player != null) player.release();
        player = null;
        status.setText(HINT);
    }

    void stop() { taps.reset(); release(); }

    @Override public void onBackPressed() {
        if (path.size()>1) {
            path.remove(path.size()-1);
            open(path.remove(path.size()-1));
        } else dismiss();
    }

    @Override protected void onStop() {
        ++generation;
        stop();
        worker.shutdownNow();
        super.onStop();
    }
}
