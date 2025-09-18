#!/usr/bin/env python3
#
# Copyright (c) 2006-2025, RT-Thread Development Team
#
# SPDX-License-Identifier: Apache-2.0
#
# Change Logs:
# Date           Author       Notes
# 2025-01-03     Copilot      BSP slimming analysis tool for RT-Thread 2025 roadmap
#

"""
BSP Slimming Analysis Tool

This tool analyzes BSP directories to identify:
1. Duplicate files across BSPs
2. Large files that could be optimized
3. Unused or redundant configuration files
4. Opportunities for code sharing

Part of the RT-Thread 2025 roadmap BSP slimming plan.
"""

import os
import sys
import hashlib
import json
import argparse
from pathlib import Path
from collections import defaultdict, Counter
from typing import Dict, List, Set, Tuple

class BSPAnalyzer:
    def __init__(self, rt_thread_root: str):
        self.rt_thread_root = Path(rt_thread_root)
        self.bsp_root = self.rt_thread_root / "bsp"
        self.file_hashes = defaultdict(list)
        self.file_sizes = {}
        self.duplicate_files = defaultdict(list)
        
    def calculate_file_hash(self, file_path: Path) -> str:
        """Calculate MD5 hash of a file"""
        hash_md5 = hashlib.md5()
        try:
            with open(file_path, "rb") as f:
                for chunk in iter(lambda: f.read(4096), b""):
                    hash_md5.update(chunk)
            return hash_md5.hexdigest()
        except (IOError, OSError):
            return ""
    
    def should_analyze_file(self, file_path: Path) -> bool:
        """Check if file should be analyzed"""
        # Skip certain file types
        skip_extensions = {'.bin', '.o', '.obj', '.a', '.lib', '.hex', '.elf', 
                          '.img', '.iso', '.zip', '.tar', '.gz', '.bz2'}
        
        if file_path.suffix.lower() in skip_extensions:
            return False
            
        # Skip hidden files and directories
        if any(part.startswith('.') for part in file_path.parts):
            return False
            
        # Skip certain directories
        skip_dirs = {'__pycache__', 'build', 'Debug', 'Release', 'dist'}
        if any(part in skip_dirs for part in file_path.parts):
            return False
            
        return True
    
    def analyze_bsp_directory(self, bsp_name: str) -> Dict:
        """Analyze a single BSP directory"""
        bsp_path = self.bsp_root / bsp_name
        if not bsp_path.is_dir():
            return {}
            
        analysis = {
            'name': bsp_name,
            'path': str(bsp_path),
            'total_files': 0,
            'total_size': 0,
            'file_types': Counter(),
            'large_files': [],
            'config_files': [],
            'driver_files': [],
            'library_files': []
        }
        
        for file_path in bsp_path.rglob('*'):
            if not file_path.is_file() or not self.should_analyze_file(file_path):
                continue
                
            analysis['total_files'] += 1
            file_size = file_path.stat().st_size
            analysis['total_size'] += file_size
            
            # Track file types
            ext = file_path.suffix.lower()
            analysis['file_types'][ext] += 1
            
            # Track large files (> 100KB)
            if file_size > 100 * 1024:
                analysis['large_files'].append({
                    'path': str(file_path.relative_to(bsp_path)),
                    'size': file_size
                })
            
            # Categorize files
            rel_path = str(file_path.relative_to(bsp_path))
            if any(x in rel_path.lower() for x in ['config', 'kconfig', '.config']):
                analysis['config_files'].append(rel_path)
            elif any(x in rel_path.lower() for x in ['driver', 'drv']):
                analysis['driver_files'].append(rel_path)
            elif any(x in rel_path.lower() for x in ['lib', 'library', 'libraries']):
                analysis['library_files'].append(rel_path)
            
            # Calculate hash for duplicate detection
            file_hash = self.calculate_file_hash(file_path)
            if file_hash:
                self.file_hashes[file_hash].append(str(file_path))
                self.file_sizes[str(file_path)] = file_size
        
        return analysis
    
    def find_duplicates(self) -> Dict:
        """Find duplicate files across BSPs"""
        duplicates = {}
        total_wasted_space = 0
        
        for file_hash, file_list in self.file_hashes.items():
            if len(file_list) > 1:
                # Calculate wasted space (all copies except one)
                file_size = self.file_sizes.get(file_list[0], 0)
                wasted_space = file_size * (len(file_list) - 1)
                total_wasted_space += wasted_space
                
                duplicates[file_hash] = {
                    'files': file_list,
                    'count': len(file_list),
                    'size': file_size,
                    'wasted_space': wasted_space
                }
        
        return {
            'duplicate_groups': duplicates,
            'total_duplicate_groups': len(duplicates),
            'total_wasted_space': total_wasted_space
        }
    
    def generate_recommendations(self, bsp_analyses: List[Dict], 
                               duplicates: Dict) -> List[str]:
        """Generate optimization recommendations"""
        recommendations = []
        
        # Large file recommendations
        all_large_files = []
        for analysis in bsp_analyses:
            all_large_files.extend(analysis['large_files'])
        
        if all_large_files:
            recommendations.append(
                f"🔍 Found {len(all_large_files)} large files (>100KB). "
                f"Consider compressing or optimizing these files."
            )
        
        # Duplicate file recommendations
        if duplicates['total_duplicate_groups'] > 0:
            wasted_mb = duplicates['total_wasted_space'] / (1024 * 1024)
            recommendations.append(
                f"📂 Found {duplicates['total_duplicate_groups']} groups of duplicate files "
                f"wasting {wasted_mb:.1f}MB. Consider creating shared libraries."
            )
        
        # Library consolidation recommendations
        library_bsps = [a for a in bsp_analyses if a['library_files']]
        if len(library_bsps) > 3:
            recommendations.append(
                f"📚 {len(library_bsps)} BSPs have library directories. "
                f"Consider consolidating common libraries to components/."
            )
        
        # Configuration file recommendations
        config_counts = [len(a['config_files']) for a in bsp_analyses]
        if config_counts and max(config_counts) > 10:
            recommendations.append(
                f"⚙️ Some BSPs have many config files (max: {max(config_counts)}). "
                f"Consider using Kconfig templates."
            )
        
        return recommendations
    
    def analyze_all_bsps(self) -> Dict:
        """Analyze all BSPs and generate comprehensive report"""
        if not self.bsp_root.exists():
            raise FileNotFoundError(f"BSP directory not found: {self.bsp_root}")
        
        bsp_analyses = []
        bsp_names = [d.name for d in self.bsp_root.iterdir() 
                    if d.is_dir() and not d.name.startswith('.')]
        
        print(f"Analyzing {len(bsp_names)} BSPs...")
        
        for i, bsp_name in enumerate(bsp_names, 1):
            print(f"  [{i}/{len(bsp_names)}] {bsp_name}")
            analysis = self.analyze_bsp_directory(bsp_name)
            if analysis:
                bsp_analyses.append(analysis)
        
        duplicates = self.find_duplicates()
        recommendations = self.generate_recommendations(bsp_analyses, duplicates)
        
        # Calculate summary statistics
        total_files = sum(a['total_files'] for a in bsp_analyses)
        total_size = sum(a['total_size'] for a in bsp_analyses)
        
        return {
            'summary': {
                'total_bsps': len(bsp_analyses),
                'total_files': total_files,
                'total_size_mb': total_size / (1024 * 1024),
                'avg_files_per_bsp': total_files / len(bsp_analyses) if bsp_analyses else 0,
                'avg_size_per_bsp_mb': (total_size / len(bsp_analyses)) / (1024 * 1024) if bsp_analyses else 0
            },
            'bsp_analyses': bsp_analyses,
            'duplicates': duplicates,
            'recommendations': recommendations
        }

def main():
    parser = argparse.ArgumentParser(
        description='BSP Slimming Analysis Tool for RT-Thread 2025 Roadmap',
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  python bsp_analysis.py --rt-thread-root /path/to/rt-thread
  python bsp_analysis.py --output analysis_report.json
  python bsp_analysis.py --top-duplicates 10
        """
    )
    
    parser.add_argument('--rt-thread-root', 
                       default=os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                       help='Path to RT-Thread root directory')
    parser.add_argument('--output', '-o',
                       help='Output JSON file for detailed analysis')
    parser.add_argument('--top-duplicates', type=int, default=5,
                       help='Number of top duplicate groups to show')
    
    args = parser.parse_args()
    
    try:
        analyzer = BSPAnalyzer(args.rt_thread_root)
        results = analyzer.analyze_all_bsps()
        
        # Print summary
        summary = results['summary']
        print("\n" + "="*60)
        print("RT-Thread BSP Slimming Analysis Report")
        print("="*60)
        print(f"Total BSPs analyzed: {summary['total_bsps']}")
        print(f"Total files: {summary['total_files']:,}")
        print(f"Total size: {summary['total_size_mb']:.1f} MB")
        print(f"Average files per BSP: {summary['avg_files_per_bsp']:.0f}")
        print(f"Average size per BSP: {summary['avg_size_per_bsp_mb']:.1f} MB")
        
        # Print duplicate analysis
        duplicates = results['duplicates']
        if duplicates['total_duplicate_groups'] > 0:
            print(f"\nDuplicate Analysis:")
            print(f"  Duplicate groups: {duplicates['total_duplicate_groups']}")
            print(f"  Wasted space: {duplicates['total_wasted_space'] / (1024*1024):.1f} MB")
            
            print(f"\nTop {args.top_duplicates} Duplicate Groups:")
            sorted_duplicates = sorted(
                duplicates['duplicate_groups'].items(),
                key=lambda x: x[1]['wasted_space'],
                reverse=True
            )
            
            for i, (hash_val, dup_info) in enumerate(sorted_duplicates[:args.top_duplicates], 1):
                print(f"  {i}. {dup_info['count']} copies, "
                      f"{dup_info['wasted_space'] / 1024:.1f} KB wasted")
                for file_path in dup_info['files'][:3]:  # Show first 3 files
                    rel_path = Path(file_path).relative_to(analyzer.rt_thread_root)
                    print(f"     - {rel_path}")
                if len(dup_info['files']) > 3:
                    print(f"     ... and {len(dup_info['files']) - 3} more")
        
        # Print recommendations
        if results['recommendations']:
            print(f"\nRecommendations:")
            for rec in results['recommendations']:
                print(f"  • {rec}")
        
        # Save detailed report if requested
        if args.output:
            with open(args.output, 'w') as f:
                json.dump(results, f, indent=2, default=str)
            print(f"\nDetailed analysis saved to: {args.output}")
        
        print(f"\nThis analysis is part of the RT-Thread 2025 roadmap BSP slimming plan.")
        print(f"For more information, see: https://github.com/RT-Thread/rt-thread/issues/9822")
        
    except Exception as e:
        print(f"Error: {e}", file=sys.stderr)
        return 1
    
    return 0

if __name__ == '__main__':
    sys.exit(main())