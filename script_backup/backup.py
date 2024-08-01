# !python3.7
# CR utilities for K1

# TODO 7.23.24
# 1.
#   Identify type of experiment folder (session, single_cal, video_cal)
#   and set upload path accordingly
# 2.
#   Add delete if older than (x days) option w/ y/N prompt
# 3.
#   Add better user output
#   Add progress bar
# 4.
#   Add local testing framework
# 5. (optional)
#   Add test to ensure we are connected to upload server and option to auto-connect if not
# Delete empty

import sys
import argparse
import os
import shutil
import re
import tqdm
import glob
import filecmp
import pdb
from datetime import datetime, timedelta
import time


from dataclasses import dataclass

# Debugging
from pdb import set_trace as st

# Define stuff
DQ_UPLOAD_PATH = r'\\192.170.210.120\RawData\ProjectFolders\Prehension\Data\DaiquiriRightHemisphere_1\sessions'
DEFAULT_SRC = r'E:\camera_data' if os.path.isdir(r'E:\camera_data') else r'D:\camera_data'
LOCAL_CAM_DIR_PREFIX = 'experiment_'
SESSION_LOG_PREFIX = 'session_'
LOG_SUBFOLDER = 'behavior'
SINGLE_FRAME_CAPTURE_SUBFOLDER = 'single_frame_capture'
# Where to search for the year folder to upload the calibrations
CALIBRATIONS_PARENT_DIR = r'\\192.170.210.120\RawData\ProjectFolders\Prehension'
CAMERAS_FOLDER_NAME = 'cameras'
DELETE_BEFORE_DATETIME = datetime.now() - timedelta(days=10)


# Recursive comparision of file contents using filecmp
def directories_are_equal(dir1, dir2):
    # Get the comparison object
    dir_comp = filecmp.dircmp(dir1, dir2)

    # Check if both directories have the same files and subdirectories
    if dir_comp.left_only or dir_comp.right_only or dir_comp.funny_files:
        return False

    # Check if files in both directories are identical
    if dir_comp.diff_files or dir_comp.funny_files:
        return False

    # Recursively check subdirectories
    for sub_dir in dir_comp.common_dirs:
        new_dir1 = os.path.join(dir1, sub_dir)
        new_dir2 = os.path.join(dir2, sub_dir)
        if not directories_are_equal(new_dir1, new_dir2):
            return False

    return True


@dataclass
class DirInfo():
    full_path: str
    date_string: str
    recording_type: str


def full_datestring_from_folder(startstring, foldername):
    pat = re.compile(startstring + r'(\d{4}_\d{2}_\d{2}_\d{2}_\d{2}_\d{2})')
    ss = os.path.basename(foldername)
    match = re.search(pat, ss)

    if not match:
        return None

    if len(match.groups()) > 0:
        return match.groups()[0]
    else:
        return None
        # raise ValueError(f'Could not parse date from input {foldername}')


# @https://stackoverflow.com/questions/12523586/python-format-size-application-converting-b-to-kb-mb-gb-tb
def humanbytes(B):
    """Return the given bytes as a human friendly KB, MB, GB, or TB string."""
    B = float(B)
    KB = float(1024)
    MB = float(KB ** 2)  # 1,048,576
    GB = float(KB ** 3)  # 1,073,741,824
    TB = float(KB ** 4)  # 1,099,511,627,776

    if B < KB:
        return '{0} {1}'.format(B, 'Bytes' if 0 == B > 1 else 'Byte')
    elif KB <= B < MB:
        return '{0:.2f} KB'.format(B / KB)
    elif MB <= B < GB:
        return '{0:.2f} MB'.format(B / MB)
    elif GB <= B < TB:
        return '{0:.2f} GB'.format(B / GB)
    elif TB <= B:
        return '{0:.2f} TB'.format(B / TB)
    else:
        return '{0:.2f} TB'.format(B / TB)


def print_copy(*args, **kwargs):
    """Simulates shutil.copy, but only prints out the targets."""
    print('{} -> {}'.format(args[0], args[1]))


class PrintCopyAccumulateSize():
    """Calculates the sum of sizes of files passed as  """

    def __init__(self, dry_run, verbose):
        self.size = 0
        self.dry_run = dry_run
        self.verbose = verbose

    def __call__(self, *args, **kwargs):
        if self.verbose > 0:
            print_copy(*args, **kwargs)
        self.size += os.path.getsize(args[0])
        if not self.dry_run:
            shutil.copy2(*args, **kwargs)

    def __str__(self):
        return humanbytes(self.size)


def copytree(src, dst, symlinks=False, ignore=None, copy_function=shutil.copy2,
             ignore_dangling_symlinks=False, make_dir=True, dir_exist_ok=False,
             overwrite_existing=None, verbose=False):

    """Recursively copy a directory tree.

    ADAPTED from shutil.py function. Changes:
        option to turn off make directory. Useful when only walking the tree with reports instead
            of copy_functions. If actually trying to copy the files, will most likely throw an
            error.
        option to make directory exist_ok true
        a callable option that asks what to do when the file already exists at the destination.
            Return True to overwrite, False to skip.
        verbose prints current source directory.

    The destination directory must not already exist.
    If exception(s) occur, an Error is raised with a list of reasons.

    If the optional symlinks flag is true, symbolic links in the
    source tree result in symbolic links in the destination tree; if
    it is false, the contents of the files pointed to by symbolic
    links are copied. If the file pointed by the symlink doesn't
    exist, an exception will be added in the list of errors raised in
    an Error exception at the end of the copy process.

    You can set the optional ignore_dangling_symlinks flag to true if you
    want to silence this exception. Notice that this has no effect on
    platforms that don't support os.symlink.

    The optional ignore argument is a callable. If given, it
    is called with the `src` parameter, which is the directory
    being visited by copytree(), and `names` which is the list of
    `src` contents, as returned by os.listdir():

        callable(src, names) -> ignored_names

    Since copytree() is called recursively, the callable will be
    called once for each directory that is copied. It returns a
    list of names relative to the `src` directory that should
    not be copied.

    The optional copy_function argument is a callable that will be used
    to copy each file. It will be called with the source path and the
    destination path as arguments. By default, copy2() is used, but any
    function that supports the same signature (like copy()) can be used.

    """

    if verbose:
        print(src)
    names = sorted(os.listdir(src))

    if ignore is not None:
        ignored_names = ignore(src, names)
    else:
        ignored_names = set()

    if make_dir:
        os.makedirs(dst, exist_ok=dir_exist_ok)
    errors = []
    for name in names:
        if name in ignored_names:
            continue
        srcname = os.path.join(src, name)
        dstname = os.path.join(dst, name)
        try:
            if os.path.islink(srcname):
                linkto = os.readlink(srcname)
                if symlinks:
                    # We can't just leave it to `copy_function` because legacy
                    # code with a custom `copy_function` may rely on copytree
                    # doing the right thing.
                    os.symlink(linkto, dstname)
                    shutil.copystat(srcname, dstname, follow_symlinks=not symlinks)
                else:
                    # ignore dangling symlink if the flag is on
                    if not os.path.exists(linkto) and ignore_dangling_symlinks:
                        continue
                    # otherwise let the copy occurs. copy2 will raise an error
                    if os.path.isdir(srcname):
                        copytree(
                            srcname, dstname,
                            symlinks=symlinks, ignore=ignore, copy_function=copy_function,
                            ignore_dangling_symlinks=ignore_dangling_symlinks, make_dir=make_dir,
                            dir_exist_ok=dir_exist_ok, overwrite_existing=overwrite_existing,
                            verbose=verbose)
                    else:
                        if (overwrite_existing is None or not os.path.exists(dstname) or
                                overwrite_existing(srcname, dstname)):
                            copy_function(srcname, dstname)
            elif os.path.isdir(srcname):
                copytree(
                    srcname, dstname,
                    symlinks=symlinks, ignore=ignore, copy_function=copy_function,
                    ignore_dangling_symlinks=ignore_dangling_symlinks, make_dir=make_dir,
                    dir_exist_ok=dir_exist_ok, overwrite_existing=overwrite_existing,
                    verbose=verbose)
            else:
                if (overwrite_existing is None or not os.path.exists(dstname) or
                        overwrite_existing(srcname, dstname)):
                    # Will raise a SpecialFileError for unsupported file types
                    copy_function(srcname, dstname)
        # catch the Error from the recursive copytree so that we can
        # continue with other files
        except shutil.Error as err:
            errors.extend(err.args[0])
        except OSError as why:
            errors.append((srcname, dstname, str(why)))
    try:
        shutil.copystat(src, dst)
    except OSError as why:
        # Copying file access times may fail on Windows
        if getattr(why, 'winerror', None) is None:
            errors.append((src, dst, str(why)))
    if errors:
        raise shutil.Error(errors)
    return dst


def overwrite_existing_new(srcname, dstname):
    return os.path.getmtime(srcname) > os.path.getmtime(dstname)


def main(src, dst, ask_delete=False):
    '''For each experiment folder in src (usually E:\\camera_data or D:\\camera_data)
    parse datestring full.

    In dst (something like
    S:\ProjectFolders\Prehension\Data\DaiquiriRightHemisphere_1\sessions),
    gather all 'candidate_session_folders' := folders with a subfolder called behavior and,
    a csv file in that folder with a parsable full date string (session_full_date_string_etc.)
    if match, we can check secondary characteristics
    num trials, etc. But the timestamp match is the primary and should be good for now...

    then create a cameras folder in the matched_session_folder and upload (copytree) the contents of the
    experiment folder, not experiment itself.

    Bonus. Make trackable with tqdm, could do this by spliting down the trees needed to copy a
    folder.'''

    ### 1. Gather experiment folders to upload
    # Get list of folders and dates for each candidate cam folder
    exp_dirs = []  # fill with dirs to backup
    for dname in os.listdir(src):
        exp_dir_full = os.path.join(src, dname)
        if not os.path.isdir(exp_dir_full):
            continue
        if not dname.startswith(LOCAL_CAM_DIR_PREFIX):
            continue
        exp_dir_ds = full_datestring_from_folder(LOCAL_CAM_DIR_PREFIX, dname)
        if exp_dir_ds is None:
            continue

        # Classify as 'session', 'single_cal', 'video_cal' based on contents of exp_dir_full
        # session: exp_dir_full contains subfolders camXXXXXX/trial<N != 999>/**.mp4
        # single_cal: exp_dir_full contains subfolders singleFrameCapture/**.jpg
        # video_cal: exp_dir_full contains subfolder camXXXXXXX/trial<N==999_X>/**.mp4

        recording_type = None
        # Note order matters because trial999 may be a true subcondition of trialN subdirs
        # so we check it first
        if glob.glob(os.path.join(exp_dir_full, 'cam*', 'trial999*', '*.mp4')):
            recording_type = 'videos'
        elif glob.glob(os.path.join(exp_dir_full, 'cam*', 'trial*', '*.mp4')):
            recording_type = 'session'
        elif glob.glob(os.path.join(exp_dir_full, SINGLE_FRAME_CAPTURE_SUBFOLDER+'*', '*.jpeg')):
            recording_type = 'one_shot'
        else:
            print('Warning: could not determine recording type (session/single_cal/video_cal)'
                  f'for\n{exp_dir_full}')
            continue  # continue since we don't want to add this

        exp_dirs.append(DirInfo(exp_dir_full, exp_dir_ds, recording_type))

    ### 2. Get candidate session folders
    cand_dirs = []
    for dname in os.listdir(dst):
        cand_dir_full = os.path.join(dst, dname)
        if not os.path.isdir(cand_dir_full):
            continue

        # Look for session logs with datestring
        ### if f.startswith('session') and f.endswith('.csv')
        logs = glob.glob(os.path.join(cand_dir_full, LOG_SUBFOLDER, 'session**.csv'))
        if len(logs) == 0:
            continue

        elif len(logs) > 1:
            raise ValueError('multiple candidate session files in behavior!'
                             "\n".join(logs))

        cand_ds = full_datestring_from_folder(SESSION_LOG_PREFIX, logs[0])
        if cand_ds is None:
            continue

        # If here we have a candidate session folder with date string to match
        cand_dirs.append(DirInfo(cand_dir_full, cand_ds, 'session_dir'))

    ### 3. match src and dst dirs
    def get_expected_calibration_dir_helper(dir_info, additional_path=None):
        # Expected target dir for calibration,
        # only use if recording_type is 'one_shot' or 'videos'
        folder =  os.path.join(
            CALIBRATIONS_PARENT_DIR,
            f'Calibrations_{dir_info.date_string[:4]}',
            f'{dir_info.recording_type}_{dir_info.date_string}')
        if additional_path:
            folder = os.path.join(folder, additional_path)
        os.makedirs(folder, exist_ok=True)
        return folder

    session_pairs = []
    cal_pairs = []  # single and video calibration pairs
    for exp_dir in tqdm.tqdm(exp_dirs, ncols=100, desc='matching dirs'):
        if exp_dir.recording_type == 'session':
            # Keep track of if we find match, only for recording_type == 'session'
            matched = False
            # Put this in:
            # folder, where folder/behavior/session_log_<datestring>
            # matches the exp_datestring of local folder
            # NOTE: PRESERVE FOLDER STRUCTURE (copy cam<XXXXXXX>/ contents into cam_folder)
            for cand_dir in cand_dirs:
                datestring_match = exp_dir.date_string == cand_dir.date_string
                if datestring_match:
                    # Make cameras folder if not exists
                    cams_folder = os.path.join(cand_dir.full_path, CAMERAS_FOLDER_NAME)
                    if not os.path.isdir(cams_folder):
                        os.makedirs(cams_folder, exist_ok=False)
                    # NOTE: target is cams folder
                    session_pairs.append((exp_dir.full_path, cams_folder))
                    matched = True
                    break
            if not matched:
                # If we couldn't find a match print a warning
                print("Warning could not find a matching session"
                      f" folder for {exp_dir.full_path} in {dst}")

        elif exp_dir.recording_type == 'one_shot':
            # Put this in:
            # CALIBRATIONS_PARENT_DIR/Calibrations_YYYY/one_shot_<exp_datestring>/8 jpegs
            # Go one layer in, throw error if more than one singleframe_capture folder
            single_frame_subdirs = glob.glob(
                os.path.join(exp_dir.full_path, SINGLE_FRAME_CAPTURE_SUBFOLDER+"*")
            )

            # Sanity checks
            if len(single_frame_subdirs) > 1:
                raise ValueError('More than one subfolder found in single_frame_capture dir:'
                                 f' {single_frame_subdirs}')

            if not os.path.isdir(single_frame_subdirs[0]):
                raise ValueError(f'Dir {single_frame_subdirs[0]} is not a directory')
            ## Set the dir to copy to the single_frame_capture* directory,
            # which is a child of exp_dir.
            cal_pairs.append((single_frame_subdirs[0],
                              get_expected_calibration_dir_helper(exp_dir)))

        elif exp_dir.recording_type == 'videos':
            # Put this in:
            # CALIBRATIONS_PARENT_DIR/Calibrations_YYYY/videos/trial999_<N>/8 mp4s and csvs
            # STD video calibration structure is: exp_dir.full_path/'cam*'/'trial999*'/('*.mp4', '*.csv')

            # Get all trial 999_N folders in each cam folder
            trial999_folders = [d for d in
                                glob.glob(os.path.join(exp_dir.full_path, 'cam*', 'trial999*'))
                                if os.path.isdir(d)]
            # Now for each of those add a (src, dst) upload pair
            for trial999_folder in sorted(trial999_folders):
                # copy from trial999_folder ...
                # to this folder (should be videos/trial999_folder)
                cpy_to = get_expected_calibration_dir_helper(
                    exp_dir, os.path.basename(trial999_folder))
                cal_pairs.append((trial999_folder, cpy_to))

        else:
            raise ValueError(f'DirInfo.recording type not recognized: {exp_dir.recording_type}')

    ### 4. Upload pairs
    all_pairs = session_pairs + cal_pairs
    for i, pair in enumerate(all_pairs):
        # Upload
        start_time = time.time()
        copy_function = PrintCopyAccumulateSize(False, 0)
        copytree(*pair, overwrite_existing=overwrite_existing_new, dir_exist_ok=True,
                 copy_function=copy_function)
        timedelta = str(datetime.timedelta(seconds=time.time() - start_time))
        print('\n{}: copied {} {} -> {} during {}.'.format(
            i+1, copy_function, pair[0], pair[1], timedelta))
    print()

    # print(f'Copied {len(all_pairs)} dirs, checking upload integrity')

    # ## 5. Do cleanup if completed uploads
    # delete_candidates = []
    # for exp_dir_path, cand_dir_path in tqdm.tqdm(all_pairs, ncols=100, desc='Checking integrity'):
    #     ctime_exp_dir = datetime.fromtimestamp(os.path.getctime(exp_dir_path))
    #     if ctime_exp_dir < DELETE_BEFORE_DATETIME:
    #         if directories_are_equal(*pair):
    #             delete_candidates.append(exp_dir_path)

    #         else:
    #             # Handle incorrect or partial upload ...
    #             print(f'Warning: dirs not equal {exp_dir_path}/{cand_dir_path}, continuing')

    # if ask_delete:
    #     print(f'Found {len(delete_candidates)} candidates to delete')
    #     usr_input = input('Would you like to delete the following? y/N' + '\n'.join(
    #         delete_candidates))
    #     if usr_input.lower().strip()[0] == 'y':
    #         for to_delete in delete_candidates:
    #             shutil.rmtree(to_delete)

    print('Finished.')


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="CLI for file backup")

    # Will backup anything with creation date greater than current_time - timedelta(days=lookback_days)
    #parser.add_argument('--lookback_days', type=int, default=1)
    parser.add_argument('--src', default=DEFAULT_SRC)
    parser.add_argument('--dst', default=DQ_UPLOAD_PATH)
    args = parser.parse_args(sys.argv[1:])

    # Do the thing
    main(args.src, args.dst)
