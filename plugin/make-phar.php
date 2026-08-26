<?php

/*
 *
 *
 *  _   _ _____ ___________            _            _
 * | | | /  __ \_   _| ___ \          | |          | |
 * | |_| | /  \/ | | | |_/ /__ _ _ __ | | _____  __| |
 * |  _  | |     | | |    // _` | '_ \| |/ / _ \/ _` |
 * | | | | \__/\ | | | |\ \ (_| | | | |   <  __/ (_| |
 * \_| |_/\____/ \_/ \_| \_\__,_|_| |_|_|\_\___|\__,_|
 *
 *
 *
 *  Copyright (c) 2026 BitPvP. All rights reserved.
 *
 *  This software and its source code are the exclusive property of
 *  BitPvP. No part of this software may be copied, modified,
 *  distributed, published, reverse engineered, or used in any form,
 *  in whole or in part, without the prior written permission of the
 *  copyright holder.
 *
 *  @link https://www.github.com/bitpvp-new
 *
 *
 */

declare(strict_types=1);

if (ini_get('phar.readonly') === '1') {
	echo 'Set phar.readonly to 0 with -dphar.readonly=0' . PHP_EOL;
	exit(1);
}

$start = microtime(true);

/**
 * @link https://github.com/pmmp/PocketMine-MP/blob/stable/build/server-phar.php
 */
$dir = rtrim(str_replace('/', DIRECTORY_SEPARATOR, __DIR__ . DIRECTORY_SEPARATOR), DIRECTORY_SEPARATOR) . DIRECTORY_SEPARATOR;
$regex = sprintf(
	'/^%s(%s).*/i',
	//String must start with this path...
	preg_quote($dir, '/'),
	//... and must be followed by one of these relative paths, if any were specified. If none, this will produce a null capturing group which will allow anything.
	implode('|', array_map(static function (string $string) : string { return preg_quote($string, '/'); }, ['src', 'resources', 'plugin.yml', '.poggit.yml']))
);

$files = [];
$iterator = new RegexIterator(
	new RecursiveIteratorIterator(new RecursiveDirectoryIterator($dir, FilesystemIterator::SKIP_DOTS | FilesystemIterator::FOLLOW_SYMLINKS | FilesystemIterator::CURRENT_AS_PATHNAME)),
	$regex
);
foreach ($iterator as $file) {
	$files[str_replace($dir, '', $file)] = file_get_contents($file);
}

$composerFile = __DIR__ . DIRECTORY_SEPARATOR . 'composer.json';
if (is_file($composerFile)) {
	$vendorPath = __DIR__ . DIRECTORY_SEPARATOR . 'vendor';
	if (!is_dir($vendorPath)) {
		exec('composer install --no-progress --no-dev --prefer-dist --optimize-autoloader --ignore-platform-reqs');
	}

	$composerData = json_decode(file_get_contents($composerFile), true);

	$injectableDependencies = [];
	foreach ($composerData['require'] ?? [] as $dependency => $version) {
		if (isPlatformPackage($dependency)) {
			continue;
		}
		searchInjectableDependencies($dependency, $vendorPath, $injectableDependencies);
	}

	foreach ($injectableDependencies as $dependency => $directory) {
		$src = 'src' . DIRECTORY_SEPARATOR . str_replace(['/', '\\'], DIRECTORY_SEPARATOR, $dependency);

		$iterator = new RecursiveIteratorIterator(
			new RecursiveDirectoryIterator($directory, FilesystemIterator::SKIP_DOTS | FilesystemIterator::FOLLOW_SYMLINKS | FilesystemIterator::CURRENT_AS_PATHNAME)
		);

		foreach ($iterator as $file) {
			$srcPos = strpos($file, $src);

			if ($srcPos === false) {
				continue;
			}

			$filePath = 'src' . DIRECTORY_SEPARATOR . substr($file, $srcPos + 4);
			$files[$filePath] = file_get_contents($file);
		}
	}
}

$pharPath = __DIR__ . DIRECTORY_SEPARATOR . basename(__DIR__) . '.phar';
if (file_exists($pharPath)) {
	Phar::unlinkArchive($pharPath);
}

$phar = new Phar($pharPath);
$phar->startBuffering();

foreach ($files as $file => $contents) {
	$phar->addFromString($file, $contents);
}

$phar->compressFiles(Phar::GZ);
$phar->stopBuffering();

echo 'Done in ' . round(microtime(true) - $start, 3) . 's' . PHP_EOL;
exit();

function searchInjectableDependencies(string $dependency, string $vendorPath, array &$injectableDependencies) : void
{
	$dependencyPath = $vendorPath . DIRECTORY_SEPARATOR . str_replace('/', DIRECTORY_SEPARATOR, $dependency);
	$composerFile = $dependencyPath . DIRECTORY_SEPARATOR . 'composer.json';
	if (is_dir($dependencyPath) && is_file($composerFile)) {
		$composerData = json_decode(file_get_contents($composerFile), true);
		if (!isset($composerData['extra']['virion'])) {
			return;
		}
		$virionData = $composerData['extra']['virion'];
		if (!is_array($virionData) || !isset($virionData['spec'])) {
			return;
		}
		$specVersion = $virionData['spec'];
		if (version_compare($specVersion, '3.0', '>') || version_compare($specVersion, '3.0', '<') || !isset($virionData['namespace-root'])) {
			return;
		}
		$injectableDependencies[$virionData['namespace-root']] = $dependencyPath;
		foreach ($composerData['require'] ?? [] as $subdependency => $version) {
			if (isPlatformPackage($subdependency)) {
				continue;
			}
			searchInjectableDependencies($subdependency, $vendorPath, $injectableDependencies);
		}
	}
}

/**
 * @link https://github.com/SOF3/pharynx/blob/a42afb5e998769ea95ae5808ec25e459b2e3a6e6/src/Args.php#L322-L324
 */
function isPlatformPackage(string $depName) : bool
{
	return preg_match('#^(php|(ext|php|lib|composer)-[^/]+)$#', $depName, $_) === 1;
}
