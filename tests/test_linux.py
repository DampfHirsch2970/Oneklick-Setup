import os
os.environ['QT_QPA_PLATFORM']='offscreen'
import sys
from pathlib import Path
import unittest
from unittest.mock import patch
import tempfile
import shutil
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Linux'))
import oneklick as o
app=o.QApplication([])

class Suite(unittest.TestCase):
    def test_limit(self):
        with self.assertRaises(ValueError):
            o.profile([('','')]*65,'')
    def test_order_and_button(self):
        w=o.Window()
        w.editor([('OBS Studio','')])
        w.plus.click()
        row=w.rows[1]
        row.name.setText('Test')
        row.up.click()
        self.assertEqual(w.rows[0].name.text(),'Test')
        for _ in range(63):w.add(f'App {_}','/a',False)
        self.assertEqual(len(w.rows),64)
        self.assertFalse(w.plus.isEnabled())
        w.remove(row)
        self.assertTrue(w.plus.isEnabled())
        w.close()
    def test_twitch(self):
        with self.assertRaises(ValueError):o.profile([], 'x/?bad')
        with patch.object(o.subprocess,'Popen') as cmd:
            o.launch({'twitch':'test_1'})
            self.assertEqual(cmd.call_args.args[0],['xdg-open','https://dashboard.twitch.tv/u/test_1/stream-manager'])
    def test_flatpak(self):
        with patch.object(o,'flatpaks',return_value={'com.obsproject.Studio'}):
            item=o.profile([('', 'com.obsproject.Studio')],'')['apps'][0]
            self.assertEqual(item['name'],'OBS Studio')
            self.assertIsNone(o.launch(item))
        with patch.object(o,'flatpaks',return_value=set()),patch.object(o.subprocess,'Popen') as cmd:
            o.launch(item)
            self.assertEqual(cmd.call_args.args[0],['flatpak','run','com.obsproject.Studio'])
    def test_shell_input(self):
        with self.assertRaises(ValueError):o.profile([('','echo abc && exit')],'')
    def test_missing(self):
        with self.assertRaises(ValueError):o.profile([('','/missing/missing')],'')
    def test_duplicate(self):
        with self.assertRaises(ValueError):o.profile([('', '/bin/true')]*2,'')
    def test_save_from_editor(self):
        with tempfile.TemporaryDirectory() as td,patch.object(o,'CONFIG',Path(td)/'profile.json'):
            w=o.Window()
            w.editor([('Hörspiel', '/bin/true'),('','/bin/false')],'demo')
            w.commit(False)
            self.assertEqual(o.read(o.CONFIG),([('Hörspiel','/bin/true'),('false','/bin/false')],'demo'))
            self.assertEqual(o.CONFIG.stat().st_mode&0o777,0o600)
    def test_real_process(self):
        with tempfile.TemporaryDirectory() as td:
            p=Path(td)/'Demo App.AppImage'
            p.write_text('#!/bin/sh\nexec sleep 5\n')
            p.chmod(0o700)
            item=o.profile([('',str(p))],'')['apps'][0]
            self.assertEqual(item['name'],'Demo App')
            proc=o.launch(item)
            self.assertEqual(proc.wait(timeout=8),0)
            shutil.copy2('/bin/cat',p)
            proc=o.subprocess.Popen([str(p)],stdin=o.subprocess.PIPE)
            try:self.assertIsNone(o.launch(item))
            finally:
                proc.stdin.close()
                proc.wait(timeout=3)
    def test_status(self):
        w=o.Window()
        w.start(dict(apps=[{'name':'A','target':'/bad'}],twitch=''))
        w.step()
        self.assertTrue(w.failed)
        w.timer.stop()
        w.close()
