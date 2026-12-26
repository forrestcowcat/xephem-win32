#!/usr/bin/env python3
# CowKit 0.16.5 (requested by Forrest Cowcat): makes cowkit_motif/tests/data/cowkit_test_5x7.ttf
# from cowkit_test_5x7.bdf (a test font made for CowKit) with tools/bdf2ttf.py, for
# fixed_fonts_test.cpp.  Needs fontTools.  Run from the CowKit folder:
#   python3 -I tools/make_test_font.py
import os, subprocess, sys
here = os.path.dirname(os.path.abspath(__file__))
data = os.path.join(here, '..', 'cowkit_motif', 'tests', 'data')
subprocess.run([sys.executable, '-I', os.path.join(here, 'bdf2ttf.py'), os.path.join(data, 'cowkit_test_5x7.bdf'),
                os.path.join(data, 'cowkit_test_5x7.ttf'), 'CowKit Test 5x7', 'Regular'], check=True)
